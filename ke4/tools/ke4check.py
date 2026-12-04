"""Strict per-function check: does a C candidate, compiled by the pinned Borland C++ 5.0, reproduce the original?

    python ke4/tools/ke4check.py CAND.c FUNC RVA [--profile NAME | --flags "-O2 -k-"] [--end RVA]

FUNC is the C name in CAND.c (public `_FUNC` in the object, cdecl), RVA the original start in WKE32.EXE. The
original extent is the candidate's size (or --end). Verdict:
  EXACT  every byte equal outside the candidate's fixup fields, AND every absolute 32-bit fixup of the candidate
         sits exactly on a relocation of the original (and no other relocation lies inside the function),
         AND every self-relative fixup has no relocation;
  DIFF   otherwise, with the first differing offset and both byte windows.
Fixup *targets* are reported for review (name of the extern / segment) but not yet verified against a symbol map.
"""
from __future__ import annotations

import json
import shlex
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / "tools"))
import bcc  # noqa: E402
import omf  # noqa: E402
import pe as pemod  # noqa: E402

IMAGE = ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE"


def symbol_va(name, img):
    """Original address of a fixup target: ke4/manifest.json "symbols" (name -> RVA hex), else a placeholder name
    ending in _<hex> (>= image base: a VA, otherwise an RVA). Segment-relative targets ("seg:...") are local to the
    candidate and stay unresolved until units are placed."""
    import re
    syms = json.loads((ROOT / "ke4/manifest.json").read_text()).get("symbols", {})
    bare = name[1:] if name.startswith("_") else name
    if bare in syms:
        return img.image_base + int(syms[bare], 16)
    mm = re.search(r"_([0-9a-f]{4,8})$", bare)
    if not mm or name.startswith("seg:"):
        return None
    v = int(mm.group(1), 16)
    return v if v >= img.image_base else img.image_base + v


def require_original(img):
    """Fail closed unless the image is the pinned original (ke4/manifest.json "original")."""
    import hashlib
    want = json.loads((ROOT / "ke4/manifest.json").read_text())["original"]["WKE32.EXE"]
    got = hashlib.sha256(img.data).hexdigest()
    if got != want["sha256"] or len(img.data) != want["size"]:
        raise SystemExit(f"ORACLE MISMATCH: {img.path} sha256 {got} != pinned {want['sha256']}")


def find_function(mods, name):
    """(module, segment index, offset, size) of public `_name` in a code segment."""
    for m in mods:
        pubs = [(n, si, o) for n, si, o, _ in m.publics if si and m.segments[si].cls.upper() == "CODE"]
        for n, si, o in pubs:
            if n in ("_" + name, name):
                # size: up to the next public in the same segment, else the segment end
                later = sorted(o2 for n2, si2, o2 in pubs if si2 == si and o2 > o)
                end = later[0] if later else m.segments[si].size
                return m, si, o, end - o
    raise SystemExit(f"check.py: no public {name} in a code segment of the candidate")


def check(cand: Path, func: str, rva: int, flags, end=None, image=IMAGE, verbose=True):
    r = bcc.compile_c(cand, flags)
    if r.rc != 0 or not r.obj:
        if verbose:
            print(f"COMPILE-ERROR {func} ({cand}):")
            print(r.out.strip())
        return {"verdict": "COMPILE-ERROR", "out": r.out}
    mods = omf.load(r.obj)
    m, si, off, size = find_function(mods, func)
    seg = m.segments[si]
    cbytes = bytes(seg.data[off:off + size])
    fix = [f for f in m.fixups if f.seg == si and off <= f.off < off + size]
    img = pemod.PE(image)
    require_original(img)
    n = (end - rva) if end else size
    obytes = img.read(rva, n)
    relocs = {x - rva for x in img.relocs if rva <= x < rva + n}
    mask = bytearray(n)
    abs_fix, rel_fix, report = set(), set(), []
    for f in fix:
        o = f.off - off
        for k in range(f.size()):
            if o + k < n:
                mask[o + k] = 1
        (rel_fix if f.self_rel else abs_fix).add(o)
        report.append({"at": o, "kind": f.kind(), "self_rel": f.self_rel, "target": m.target_name(f)})
    first = next((i for i in range(min(n, size)) if not mask[i] and cbytes[i] != obytes[i]), None)
    problems = []
    if size != n:
        problems.append(f"size {size:#x} != original extent {n:#x}")
    if first is not None:
        problems.append(f"first byte difference at +{first:#x}")
    if abs_fix - relocs:
        problems.append(f"absolute fixups without relocation at {sorted(hex(x) for x in abs_fix - relocs)}")
    if relocs - abs_fix:
        problems.append(f"relocations without candidate fixup at {sorted(hex(x) for x in relocs - abs_fix)}")
    if rel_fix & relocs:
        problems.append(f"self-relative fixups on relocations at {sorted(hex(x) for x in rel_fix & relocs)}")
    # where each fixup points: the candidate's addend + the symbol's original address must equal the original field
    unresolved = []
    for f in fix:
        o = f.off - off
        if f.size() != 4 or o + 4 > n:
            continue
        name = m.target_name(f)
        va = symbol_va(name, img)
        if va is None:
            unresolved.append(f"+{o:#x} -> {name}")
            continue
        addend = int.from_bytes(cbytes[o:o + 4], "little", signed=True)
        field = int.from_bytes(obytes[o:o + 4], "little", signed=not f.self_rel)
        if f.self_rel:
            got = img.image_base + rva + o + 4 + int.from_bytes(obytes[o:o + 4], "little", signed=True)
            want = va  # Borland leaves 0 in a call's rel32 field; any other addend is checked as an offset
            if addend not in (0, -4):
                want = va + addend
        else:
            got, want = field & 0xFFFFFFFF, (va + addend) & 0xFFFFFFFF
        if got != want:
            problems.append(f"+{o:#x} -> {name}: original points to {got:#x}, candidate to {want:#x}")
    verdict = "EXACT" if not problems and not unresolved else ("DIFF" if problems else "UNRESOLVED")
    res = {"verdict": verdict, "func": func, "rva": hex(rva), "size": size, "flags": flags,
           "problems": problems, "unresolved": unresolved, "fixups": report, "compiler_sha256": r.compiler_sha256}
    if verbose:
        print(f"{verdict} {func} @ {rva:#x} size {size:#x} flags {' '.join(flags)}" +
              ("" if verdict == "EXACT" else "  -- " + "; ".join(problems + unresolved)))
        if first is not None:
            a = max(0, first - 8)
            print(f"  candidate +{a:#x}: {cbytes[a:first + 16].hex(' ')}")
            print(f"  original  +{a:#x}: {obytes[a:first + 16].hex(' ')}")
    return res


def main(argv):
    args = argv[1:]
    flags, end = [], None
    if "--profile" in args:
        i = args.index("--profile")
        flags = bcc.profile_flags(args[i + 1])
        del args[i:i + 2]
    if "--flags" in args:
        i = args.index("--flags")
        flags += shlex.split(args[i + 1])
        del args[i:i + 2]
    if "--end" in args:
        i = args.index("--end")
        end = int(args[i + 1], 16)
        del args[i:i + 2]
    cand, func, rva = Path(args[0]), args[1], int(args[2], 16)
    res = check(cand, func, rva, flags, end)
    if "--json" in argv:
        print(json.dumps(res, indent=1))
    return 0 if res["verdict"] == "EXACT" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
