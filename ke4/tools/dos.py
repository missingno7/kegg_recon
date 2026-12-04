"""Second oracle: does the same C, compiled by the pinned Watcom C/C++32 10.0a, occur in the v4.0 DOS build?

    python ke4/tools/dos.py CAND.c FUNC [--profile NAME | --flags "-3s -ox -s"]
    from dos import find; r = find(cand, func, flags)

The DOS build (`KE.EXE` from the CD, ke4/manifest.json "original") has its own addresses, so the candidate is
*searched* in the LE code object instead of compared at an address. A hit counts only if
  - every byte outside the candidate's fixup fields is equal,
  - the candidate's absolute fixups are exactly the LE fixups inside the function (same offsets),
  - every self-relative fixup (call/jmp) has no LE fixup, and
  - each placeholder name points to one consistent target everywhere in the function.
Verdict FOUND (exactly one hit), AMBIGUOUS (several), ABSENT (none), with the DOS address and the name -> DOS
address pairs it implies (for the DOS symbol map). Watcom runs through tools/dosrun.py (hash-checked, clean env).
"""
from __future__ import annotations

import json
import shlex
import shutil
import sys
import uuid
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(HERE))  # first: ke4/tools/ke4check.py, not the v1.1 tools/check.py
import dosrun  # noqa: E402
import le as lemod  # noqa: E402
import libscan  # noqa: E402
import omf  # noqa: E402
from ke4check import find_function  # noqa: E402

MANIFEST = ROOT / "ke4/manifest.json"


def manifest():
    return json.loads(MANIFEST.read_text())


def dos_image():
    import hashlib
    want = manifest()["original"]["KE.EXE"]
    path = ROOT / want["path"]
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != want["sha256"] or len(data) != want["size"]:
        raise SystemExit(f"ORACLE MISMATCH: {path} is not the pinned v4.0 DOS KE.EXE")
    return lemod.LE(path)


_TARGET = None


def dos_target():
    """(LE, code bytes, {code offset: fixup target}) of the pinned DOS build, loaded once."""
    global _TARGET
    if _TARGET is None:
        L = dos_image()
        lefix = {o: t for obj, o, kind, t in L.resolved_fixups() if obj == 1}
        _TARGET = (L, L.object_bytes(L.objects[0]), lefix)
    return _TARGET


def scan_function(target, m, si, off, size, min_anchor=4):
    """Hits [(code offset, {name: target})] of one compiled function (module m, segment si, [off, off+size)) in
    the DOS code object: equal bytes outside fixups, absolute fixups exactly on LE fixups, none under calls,
    one consistent target per name."""
    L, code, lefix = target
    seg = m.segments[si]
    pat = bytes(seg.data[off:off + size])
    fix = [f for f in m.fixups if f.seg == si and off <= f.off < off + size]
    mask = bytearray(b"" * size)
    for f in fix:
        for k in range(f.size()):
            if 0 <= f.off - off + k < size:
                mask[f.off - off + k] = 0
    absf = {f.off - off for f in fix if not f.self_rel}
    relf = {f.off - off for f in fix if f.self_rel}
    hits = []
    for h in libscan.find_masked(code, pat, bytes(mask), min_anchor=min_anchor):
        inside = {o - h for o in lefix if h <= o < h + size}
        if inside != absf or (relf & inside):
            continue
        names, ok = {}, True
        for f in fix:
            o = f.off - off
            name = m.target_name(f)
            if f.self_rel:
                tgt = ("code", h + o + 4 + int.from_bytes(code[h + o:h + o + 4], "little", signed=True))
            else:
                t = lefix[h + o]
                addend = int.from_bytes(pat[o:o + 4], "little", signed=True)
                tgt = (t.get("obj"), t.get("off", 0) - addend)
            if names.setdefault(name, tgt) != tgt:
                ok = False
        if ok:
            hits.append((h, names))
    return hits


def compile_watcom(src: Path, flags):
    install = manifest()["toolchain_dos"]["install"]
    work = ROOT / "build/ke4/wcc" / uuid.uuid4().hex[:12]
    work.mkdir(parents=True)
    try:
        shutil.copyfile(src, work / src.name)
        r = dosrun.run("wcc386", [*flags, f"-i={ROOT / 'ke4' / 'src'}", "-fo=cand.obj", src.name],
                       install=install, cwd=work)
        obj = work / "cand.obj"
        data = obj.read_bytes() if r.rc == 0 and obj.exists() else None
        return r, data
    finally:
        shutil.rmtree(work, ignore_errors=True)


def find(cand: Path, func: str, flags, verbose=True):
    r, objdata = compile_watcom(cand, flags)
    if objdata is None:
        if verbose:
            print(f"COMPILE-ERROR {func} (Watcom):")
            print(r.out.strip())
        return {"verdict": "COMPILE-ERROR", "out": r.out}
    mods = omf.parse_object(objdata)
    m, si, off, size = find_function(mods, func)
    hits = scan_function(dos_target(), m, si, off, size)
    verdict = "FOUND" if len(hits) == 1 else ("AMBIGUOUS" if hits else "ABSENT")
    res = {"verdict": verdict, "func": func, "size": size, "flags": flags,
           "hits": [{"code_off": hex(h), "names": {n: f"{t[0]}:{t[1]:#x}" for n, t in nm.items()}}
                    for h, nm in hits]}
    if verbose:
        where = ", ".join(x["code_off"] for x in res["hits"]) or "-"
        print(f"{verdict} {func} size {size:#x} Watcom {' '.join(flags)} at code object offset {where}")
    return res


def main(argv):
    args = argv[1:]
    flags = []
    if "--profile" in args:
        i = args.index("--profile")
        flags = list(manifest()["profiles"][args[i + 1]]["flags"])
        del args[i:i + 2]
    if "--flags" in args:
        i = args.index("--flags")
        flags += shlex.split(args[i + 1])
        del args[i:i + 2]
    res = find(Path(args[0]), args[1], flags)
    if "--json" in argv:
        print(json.dumps(res, indent=1))
    return 0 if res["verdict"] == "FOUND" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
