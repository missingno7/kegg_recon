"""Verify a candidate C/ASM function (or contiguous run of functions) against KE.EXE.

    python tools/check.py CAND.c FUNC [--at 0x1234] [--end 0x1300] [--profile game-c] [--json OUT]
    python tools/check.py CAND.c --all --at 0x1234      # whole _TEXT of CAND vs original from 0x1234
    python tools/check.py DATA.c --all --at 0x10 --end 0x10 --place _DATA=0x25ec   # data-only object (empty
        # code range = link position): every data segment needs --place; contents, pointer fixups and the
        # addresses of its publics (names / manifest symbols) are verified

FUNC is the symbol in the candidate object (public or static); the original extent comes from
manifest.json (entry with that name) unless --at/--end are given.  Output: one summary line plus
JSON (default build/check/FUNC.json) with the first differences and an aligned instruction diff.

Verdict EXACT requires, over the complete extent:
  * identical length and identical bytes outside fixup fields;
  * every candidate absolute fixup (off32) sits where the original has an LE fixup, and vice versa;
  * every relocated value resolves consistently: each candidate symbol / segment binds to exactly one
    original address, which must agree with manifest.json symbols/functions when known;
  * self-relative (call/jmp rel32) fixups: the original rel32 decodes to the bound target.
Nothing is masked for the verdict; normalisation is used only for the diagnostic alignment.
"""
from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(__import__('pathlib').Path(__file__).resolve().parent.parent / 'build' / 'pylib'))
import capstone  # noqa: E402  (vendored: pip install --no-user --target build/pylib capstone==5.0.7)

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dosrun  # noqa: E402
import le as lemod  # noqa: E402
import omf  # noqa: E402
import oracle  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
_ORIG = None
CODE_OBJ = 1  # LE object holding the compared code (1 = 32-bit code, 2 = 16-bit IRQ templates)


def original():
    global _ORIG
    if _ORIG is None:
        L = lemod.LE(ROOT / "assets" / "KE.EXE")
        oracle.require_original_bytes(L.data, L.path)  # fail closed: the oracle must be the pinned original
        o = L.objects[CODE_OBJ - 1]
        code = L.object_bytes(o)[:o["vsize"]]
        fix, dfix = {}, {}
        for obj, off, typ, tgt in L.resolved_fixups():
            if obj == CODE_OBJ:
                fix[off] = (typ, tgt)
            elif obj == 3:
                dfix[off] = (typ, tgt)
        data = L.object_bytes(L.objects[2])
        _ORIG = (L, code, fix)
        original.data = (data, dfix, L.objects[2]["vsize"])
    return _ORIG


PLACE = {}  # segment name -> obj3 offset asserted with --place (verified by contents, must agree with bindings)


def check_data(mod, si, res):
    """Contents of candidate data segments (strings, initialised data) must equal the original at the
    address their code references (or their symbols) bind to; pointers inside them must be LE fixups."""
    original()
    data, dfix, vsize = original.data
    binds, probs = res["bindings"], res["problems"]
    out = []
    for di, seg in enumerate(mod.segments):
        if seg and seg.cls.upper() == "BSS" and seg.size:
            # no contents, but every bound symbol of the segment must imply the same segment base
            bases = {}
            for n, s_, o, _ in mod.publics:
                if s_ == di and n in binds:
                    ob, off = binds[n].split(":")
                    bases.setdefault(f"{ob}:{(int(off, 16) - o) & 0xFFFFFFFF:x}", []).append(n)
            if f"seg:{seg.name}" in binds:
                bases.setdefault(binds[f"seg:{seg.name}"], []).append(f"seg:{seg.name}")
            if seg.name in PLACE:
                bases.setdefault(f"3:{PLACE[seg.name]:x}", []).append(f"--place {seg.name}")
            if len(bases) > 1:
                probs.append(f"_BSS symbols imply different segment bases: {bases}")
            elif bases:
                out.append({"seg": seg.name, "base": next(iter(bases)), "size": seg.size, "status": "bss-base-consistent"})
            continue
        if not seg or di == si or seg.size == 0 or seg.cls.upper() in ("CODE", "BSS", "DEBSYM", "DEBTYP")                 or seg.frame is not None:  # debug segments ($$SYMBOLS/$$TYPES) are dropped by WLINK without `debug`
            continue
        bases = set()
        if f"seg:{seg.name}" in binds:
            bases.add(binds[f"seg:{seg.name}"])
        for n, s_, o, _ in mod.publics:
            if s_ == di and n in binds:
                ob, off = binds[n].split(":")
                bases.add(f"{ob}:{(int(off, 16) - o) & 0xFFFFFFFF:x}")
        if seg.name in PLACE:
            bases.add(f"3:{PLACE[seg.name]:x}")
        if not bases:
            out.append({"seg": seg.name, "size": seg.size, "status": "unbound"})
            probs.append(f"data segment {seg.name} ({seg.size} bytes) is not referenced by the compared code: cannot place it")
            continue
        if len(bases) > 1:
            probs.append(f"data segment {seg.name} has inconsistent bases {sorted(bases)}")
            continue
        ob, base = next(iter(bases)).split(":")
        base = int(base, 16)
        if ob != "3":
            probs.append(f"data segment {seg.name} binds to object {ob}")
            continue
        cand = bytes(seg.data)
        masked = set()
        for f in mod.fixups:
            if f.seg != di:
                continue
            masked.update(range(f.off, f.off + f.size()))
            site = base + f.off
            if site not in dfix:
                probs.append(f"{seg.name}+{f.off:#x}: candidate pointer, no original LE fixup at 3:{site:x}")
                continue
            typ, tgt = dfix[site]
            key, addend = resolve_fixup(mod, f, di)
            v = f"{tgt.get('obj')}:{(tgt.get('off', 0) - addend) & 0xFFFFFFFF:x}"
            if key in binds and binds[key] != v:
                probs.append(f"binding conflict {key}: {binds[key]} vs {v} (data pointer)")
            binds.setdefault(key, v)
        for site in dfix:
            if base <= site < base + seg.size and (site - base) not in masked:
                probs.append(f"original LE fixup at 3:{site:x} inside {seg.name} has no candidate pointer")
        orig = data[base:base + seg.size]
        orig = orig + bytes(seg.size - len(orig))  # beyond initialised pages reads as zero
        nd = [i for i in range(seg.size) if i not in masked and orig[i] != cand[i]]
        if nd:
            probs.append(f"{seg.name} contents differ at 3:{base + nd[0]:x} ({len(nd)} bytes)")
        out.append({"seg": seg.name, "base": f"3:{base:x}", "size": seg.size, "diff_bytes": len(nd)})
    res["data"] = out


def manifest():
    return json.loads((ROOT / "manifest.json").read_text())


def known_symbols(man):
    """name -> 'obj:offset' string for every symbol with a fixed original address."""
    out = {}
    for f in man.get("functions", []):
        if f.get("name"):
            out[f["name"]] = f"{f.get('object', 1)}:{int(f['start'], 16):x}"
    for k, v in man.get("symbols", {}).items():
        out[k] = v
    for k, v in man.get("runtime", {}).get("publics", {}).items():
        out[k] = v  # library publics: proven addresses, override anything recorded from candidates
    return out


def runtime_gate(res, man):
    """A binding into the runtime library region must name a library public at exactly that address."""
    rt = man.get("runtime", {})
    pubs = rt.get("publics", {})
    if not pubs:
        return
    by_addr = {}
    for k, v in pubs.items():
        by_addr.setdefault(v, set()).add(k)
    lo = min(int(x["start"], 16) for x in rt["members"])
    hi = max(int(x["end"], 16) for x in rt["members"])
    for k, v in res["bindings"].items():
        if not v.startswith("1:") or k.startswith(("seg:", "grp:", "sel:")):
            continue
        a = int(v[2:], 16)
        if lo <= a < hi and k not in by_addr.get(v, ()):
            names = sorted(by_addr.get(v, ())) or ["(no library entry point here)"]
            res["problems"].append(f"{k} binds to runtime address {v}; the library entry there is {', '.join(names)}")


def project_headers(src: Path) -> dict:
    """Project headers visible to `#include "x.h"` in SRC: every src/*.h, overridden by *.h next to SRC (a worker
    directory may carry rewritten headers).  Compiles copy exactly these files next to the compiled copy."""
    out = {p.name.lower(): p for p in sorted((ROOT / "src").glob("*.h"))}
    if src.parent.resolve() != (ROOT / "src").resolve():
        out.update({p.name.lower(): p for p in sorted(src.parent.glob("*.h"))})
    return dict(sorted(out.items()))


def headers_digest(src: Path) -> str:
    h = hashlib.sha256()
    for name, p in project_headers(src).items():
        h.update(name.encode() + b"\0" + hashlib.sha256(p.read_bytes()).hexdigest().encode() + b"\n")
    return h.hexdigest()


def _copy_headers(src: Path, dest: Path):
    for name, p in project_headers(src).items():
        shutil.copyfile(p, dest / name.upper())


def compile_candidate(src: Path, profile: str, outdir: Path, host: str = "nt"):
    cfg = dosrun.config()
    prof = cfg["profiles"][profile]
    outdir.mkdir(parents=True, exist_ok=True)
    obj = outdir / (src.stem + ".obj")
    if obj.exists():
        obj.unlink()
    tool = prof.get("tool", "wcc386")
    if tool == "wcc386" and prof.get("host"):
        host = prof["host"]  # a pinned host is part of the profile (e.g. -ot literal padding leaks host memory)
    if tool in ("masm", "ml", "tasm"):
        # MASM/TASM are real-mode DOS tools and use positional source/object
        # arguments rather than Watcom's -fo switch.  Compile an isolated,
        # short-named copy so DOS path parsing does not depend on the caller's
        # directory or a long Windows path.
        asm_src = outdir / "CAND.ASM"
        asm_obj = outdir / "CAND.OBJ"
        shutil.copyfile(src, asm_src)
        if asm_obj.exists():
            asm_obj.unlink()
        if tool == "ml":
            args = [*prof.get("flags", []), "/c", "/FoCAND.OBJ", "CAND.ASM"]
        elif tool == "masm":
            args = [*prof.get("flags", []), "CAND.ASM,CAND.OBJ,NUL,NUL;"]
        else:
            args = [*prof.get("flags", []), "CAND.ASM,CAND.OBJ"]
        asm_host = prof.get("host", "msdos")
        r = dosrun.run(tool, args, install=prof["install"], host=asm_host, cwd=outdir)
        (outdir / (src.stem + ".log")).write_text(r.out)
        if r.rc != 0 or not asm_obj.exists():
            raise SystemExit(f"ASSEMBLY FAILED rc={r.rc}\n{r.out}")
        if asm_obj != obj:
            shutil.copyfile(asm_obj, obj)
        return obj, r
    win = lambda p: str(p).replace("/", "\\")  # Watcom reads '/' as an option prefix
    if tool == "wasm":
        args = [*prof["flags"], f"-fo={win(obj)}", src.name]
    else:
        args = [*prof["flags"], f"-fo={win(obj)}", f"-i={win(ROOT / 'include')}", src.name]
    if host == "dosbox":  # DOS paths: compile a copy inside the work dir
        shutil.copyfile(src, outdir / "CAND.C")
        _copy_headers(src, outdir)
        args = [a for a in args if not a.startswith(("-fo=", "-i=")) and a != src.name] + ["-fo=CAND.OBJ", "CAND.C"]
        r = dosrun.run(tool, args, install=prof["install"], cwd=outdir, host="dosbox")
        if (outdir / "CAND.OBJ").exists():
            (outdir / "CAND.OBJ").rename(obj)
    else:
        # Watcom 10.0 overflows fixed-size path buffers on long paths (crash 0xC0000005 or bogus errors when the
        # checkout lives deep in the file system): always compile a copy with short relative names in a short dir.
        short_root = Path(os.environ.get("KEGG_TMP", Path(ROOT.anchor) / "kgtmp"))
        short_root.mkdir(parents=True, exist_ok=True)
        sd = Path(tempfile.mkdtemp(prefix="c", dir=short_root))
        try:
            shutil.copyfile(src, sd / "CAND.C")
            _copy_headers(src, sd)
            args = [a for a in args if not a.startswith(("-fo=", "-i=")) and a != src.name] + ["-fo=CAND.OBJ", "CAND.C"]
            r = dosrun.run(tool, args, install=prof["install"], cwd=sd)
            if (sd / "CAND.OBJ").exists():
                shutil.copyfile(sd / "CAND.OBJ", obj)
        finally:
            shutil.rmtree(sd, ignore_errors=True)
    (outdir / (src.stem + ".log")).write_text(r.out)
    if r.rc != 0 or not obj.exists():
        raise SystemExit(f"COMPILE FAILED rc={r.rc}\n{r.out}")
    return obj, r


def code_segment(mod, func=None, data_only=False):
    segs = [i for i, s in enumerate(mod.segments) if s and s.cls.upper() == "CODE" and s.size]
    if data_only:  # data-only object (empty code range): its CODE segment must be empty
        if segs:
            raise SystemExit(f"data-only check (empty range) but the object has code: {[mod.segments[i].name for i in segs]}")
        empty = [i for i, s in enumerate(mod.segments) if s and s.cls.upper() == "CODE"]
        if not empty:
            raise SystemExit("data-only check: the object has no CODE segment")
        return empty[0]
    if func and len(segs) > 1:  # e.g. several paragraph-aligned USE16 template segments: take the one defining func
        own = [s for n, s, o, _ in mod.publics if n == func and s in segs]
        if own:
            return own[0]
    if len(segs) != 1:
        raise SystemExit(f"expected one non-empty CODE segment, got {[mod.segments[i].name for i in segs]}")
    return segs[0]


def symbol_extents(mod, si):
    """Sorted [(offset, name)] of all publics (incl. static) in segment si."""
    return sorted((o, n) for n, s, o, _ in mod.publics if s == si)


def resolve_fixup(mod, f, seg_si):
    """Return (key, addend) where key names what the candidate points at."""
    seg = mod.segments[f.seg]
    field = int.from_bytes(seg.data[f.off:f.off + 4], "little", signed=f.self_rel)
    m, d = f.target
    m &= 3
    if m == 2:
        key = mod.externs[d]
        # a local/public defined here resolves to its segment
        for n, s, o, _ in mod.publics:
            if n == key:
                key = f"{n}"
                break
    elif m == 0:
        key = "seg:" + mod.segments[d].name
    elif m == 1:
        key = "grp:" + mod.groups[d][0]
    else:
        key = f"?{f.target}"
    return key, f.disp + field


def link_constant16(mod, f, si, rel, orig, a0, ofix, probs):
    """16-bit fixups that WLINK resolves to constants (no LE fixup): off16 (absolute or self-relative) to the
    compared USE16 segment itself (a paragraph segment is its own frame) and ptr16:16 to an absolute (AT) segment.
    The original bytes must equal the computed constant."""
    m, d = f.target
    seg = mod.segments[f.seg]
    field = int.from_bytes(seg.data[f.off:f.off + 2], "little")
    tseg = mod.segments[d] if (m & 3) == 0 else None
    if a0 + rel in ofix:
        probs.append(f"original has an LE fixup at +{rel:#x} where the candidate has a link-time constant")
        return
    if f.loc == 1 and f.self_rel and tseg is not None and d == si and not seg.use32:
        want = ((f.disp + field - (f.off + 2)) & 0xFFFF).to_bytes(2, "little")  # near call/jmp inside the segment
    elif f.loc == 1 and tseg is not None and d == si and not seg.use32:
        want = ((f.disp + field) & 0xFFFF).to_bytes(2, "little")
    elif f.loc == 3 and tseg is not None and tseg.frame is not None:
        want = ((f.disp + field) & 0xFFFF).to_bytes(2, "little") + tseg.frame.to_bytes(2, "little")
    else:
        probs.append(f"unsupported candidate fixup {f.kind()} at +{rel:#x}")
        return
    if orig[rel:rel + len(want)] != want:
        probs.append(f"link-time constant at +{rel:#x}: candidate {want.hex()} != original {orig[rel:rel + len(want)].hex()}")


def compare(mod, si, c0, c1, a0, orig_len=None):
    L, code, ofix = original()
    cand = bytes((mod.segments[si].data or b"")[c0:c1])
    n = c1 - c0
    olen = orig_len if orig_len is not None else n
    orig = code[a0:a0 + olen]
    res = {"cand_range": [hex(c0), hex(c1)], "orig_range": [hex(a0), hex(a0 + olen)],
           "cand_size": n, "orig_size": olen, "problems": [], "bindings": {}, "byte_diffs": 0}
    probs = res["problems"]
    if n != olen:
        probs.append(f"size {n} != original {olen}")
    fix_sites = {}
    for f in mod.fixups:
        if f.seg == si and c0 <= f.off < c1:
            fix_sites[f.off - c0] = f
    masked = set()
    binds = res["bindings"]

    def bind(key, value, where):
        if key in binds and binds[key] != value:
            probs.append(f"binding conflict {key}: {binds[key]} vs {value} at +{where:#x}")
        binds.setdefault(key, value)

    for rel, f in sorted(fix_sites.items()):
        size = f.size()
        masked.update(range(rel, rel + size))
        key, addend = resolve_fixup(mod, f, si)
        if f.loc == 2 and not f.self_rel:  # base16 selector -> LE sel16 fixup to the target's object
            osite = a0 + rel
            if osite not in ofix or ofix[osite][0] != "sel16":
                probs.append(f"candidate selector fixup at +{rel:#x} ({key}) has no original sel16 LE fixup")
            else:
                bind("sel:" + key, f"obj{ofix[osite][1].get('obj')}", rel)
            continue
        if f.loc in (1, 3) and (not f.self_rel or f.loc == 1):
            link_constant16(mod, f, si, rel, orig, a0, ofix, probs)
            continue
        if f.loc not in (9, 13):
            probs.append(f"unsupported candidate fixup {f.kind()} at +{rel:#x} -> {key}")
            continue
        if rel + 4 > olen:
            continue
        ofield = int.from_bytes(orig[rel:rel + 4], "little")
        osite = a0 + rel
        if f.self_rel:
            if osite in ofix:
                probs.append(f"original has LE fixup at self-relative site +{rel:#x}")
            tgt = (osite + 4 + (ofield - (1 << 32) if ofield & 0x80000000 else ofield)) & 0xFFFFFFFF
            bind(key, f"1:{(tgt - addend) & 0xFFFFFFFF:x}", rel)
        else:
            if osite not in ofix:
                probs.append(f"no original LE fixup at absolute site +{rel:#x} ({key})")
                continue
            typ, tgt = ofix[osite]
            if typ != "off32":
                probs.append(f"original fixup type {typ} at +{rel:#x}")
            tobj, toff = tgt.get("obj"), tgt.get("off", 0)
            if toff != ofield:
                probs.append(f"original field {ofield:#x} != LE target {toff:#x} at +{rel:#x}")
            bind(key, f"{tobj}:{(toff - addend) & 0xFFFFFFFF:x}", rel)
    for osite in ofix:
        if a0 <= osite < a0 + olen and (osite - a0) not in fix_sites:
            probs.append(f"original LE fixup at +{osite - a0:#x} has no candidate fixup")
    diffs = [i for i in range(min(n, olen)) if i not in masked and cand[i] != orig[i]]
    res["byte_diffs"] = len(diffs)
    if diffs:
        res["first_byte_diff"] = hex(diffs[0])
        probs.append(f"{len(diffs)} byte(s) differ, first at +{diffs[0]:#x} (orig {a0 + diffs[0]:#x})")
    return res, cand, orig, masked


NAME_RX = re.compile(r"^([fga])_([0-9a-f]+)$")


def check_bindings(res, man, own_names):
    runtime_gate(res, man)
    known = known_symbols(man)  # manifest names (object-qualified) take precedence over the name convention
    new = {}
    for k, v in res["bindings"].items():
        if k.startswith("seg:") or k.startswith("grp:"):
            new[k] = v
            continue
        m = NAME_RX.match(k)
        if m and k not in known:  # address-named symbol not in the manifest: the name is the claim
            want = f"{3 if m.group(1) == 'g' else 1}:{int(m.group(2), 16):x}"
            if v != want:
                res["problems"].append(f"{k} binds to {v}, but its name says {want}")
        if k in known:
            if known[k] != v:
                res["problems"].append(f"binding {k}={v} contradicts manifest {known[k]}")
        else:
            new[k] = v
    res["new_bindings"] = new


def disasm(buf, base, masked_rel):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32 if CODE_OBJ != 2 else capstone.CS_MODE_16)
    out = []
    for ins in md.disasm(buf, base):
        rel = ins.address - base
        nb = "".join("xx" if rel + k in masked_rel else f"{b:02x}" for k, b in enumerate(ins.bytes))
        out.append({"a": ins.address, "b": ins.bytes.hex(), "n": nb, "t": f"{ins.mnemonic} {ins.op_str}".strip()})
    return out


def norm(i):
    return i["n"]


def instruction_diff(cand, orig, a0, masked):
    ci = disasm(cand, a0, masked)
    oi = disasm(orig, a0, masked)
    sm = difflib.SequenceMatcher(a=[norm(x) for x in oi], b=[norm(x) for x in ci], autojunk=False)
    ops, first = [], None
    eq = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            eq += i2 - i1
            continue
        if first is None:
            first = oi[i1]["a"] if i1 < len(oi) else a0 + len(orig)
        if len(ops) < 12:
            ops.append({"op": tag, "orig": [f"{x['a']:05x} {x['t']}" for x in oi[i1:i2][:6]],
                        "cand": [f"{x['t']}" for x in ci[j1:j2][:6]]})
    return {"orig_insns": len(oi), "cand_insns": len(ci), "equal_insns": eq,
            "first_diff_insn": hex(first) if first is not None else None, "islands": ops}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("func", nargs="?")
    ap.add_argument("--at")
    ap.add_argument("--end")
    ap.add_argument("--all", action="store_true", help="compare the whole CODE segment")
    ap.add_argument("--profile", default="game-c")
    ap.add_argument("--json")
    ap.add_argument("--obj", help="use an existing object instead of compiling")
    ap.add_argument("--host", default="nt", help="nt (default) or dosbox (independent DOS/4GW host)")
    ap.add_argument("--place", action="append", default=[], metavar="SEG=OFF",
                    help="assert where a data segment not referenced by the compared code lies in obj3 "
                         "(e.g. CONST=0x4); verified by contents and pointer fixups")
    ap.add_argument("--object", type=int, help="LE object of the original code (default: manifest entry, else 1)")
    a = ap.parse_args(argv[1:])
    global CODE_OBJ
    for pl in a.place:
        k, v = pl.split("=")
        PLACE[k] = int(v, 16)
    ent = next((f for f in manifest().get("functions", []) if f.get("name") == a.func), None)
    CODE_OBJ = a.object or (ent or {}).get("object", 1)
    src = Path(a.source).resolve()
    man = manifest()
    tag = a.func or src.stem
    outdir = ROOT / "build" / "check" / tag
    if a.obj:
        mod = omf.load(Path(a.obj))[0]
    else:
        (ROOT / "build" / "tmp").mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix=tag + "-", dir=ROOT / "build" / "tmp"))
        try:
            objp, _ = compile_candidate(src, a.profile, work, a.host)
            mod = omf.load(objp)[0]
        finally:
            shutil.rmtree(work, ignore_errors=True)
    # data-only unit: --all with an empty range (--at X --end X = its link position); every data segment must be
    # placed with --place and is verified by contents and pointer fixups; its publics bind to where they lie
    data_only = bool(a.all and a.at and a.end and int(a.at, 16) == int(a.end, 16))
    si = code_segment(mod, None if a.all else a.func, data_only)
    ext = symbol_extents(mod, si)
    seg_end = mod.segments[si].size
    if a.all:
        c0, c1 = 0, seg_end
    else:
        names = [n for _, n in ext]
        if a.func not in names:
            raise SystemExit(f"{a.func} not defined in candidate; symbols: {names}")
        k = names.index(a.func)
        c0 = ext[k][0]
        c1 = next((o for o, _ in ext[k + 1:] if o > c0), seg_end)  # aliases at the same offset do not end it
    entry = next((f for f in man.get("functions", []) if f.get("name") == a.func), None)
    if a.at:
        a0 = int(a.at, 16)
        olen = int(a.end, 16) - a0 if a.end else None
    elif entry:
        a0 = int(entry["start"], 16)
        olen = int(entry["end"], 16) - a0
    else:
        raise SystemExit("original address unknown: give --at (and --end) or add the function to manifest.json")
    if a.all and olen is None:
        olen = c1 - c0
    res, cand, orig, masked = compare(mod, si, c0, c1, a0, olen)
    check_data(mod, si, res)
    if data_only:
        placed = {d["seg"]: int(d["base"].split(":")[1], 16) for d in res["data"] if "base" in d}
        for di, seg in enumerate(mod.segments):
            if seg and di != si and seg.size and seg.cls.upper() not in ("CODE", "DEBSYM", "DEBTYP")                     and seg.frame is None and seg.name not in placed:
                res["problems"].append(f"data-only unit: segment {seg.name} ({seg.size} bytes) not placed (--place)")
        for n, s_, o, loc in mod.publics:
            seg = mod.segments[s_]
            if seg and seg.name in placed and not loc:
                res["bindings"][n] = f"3:{placed[seg.name] + o:x}"   # checked against names/manifest below
    if dosrun.config()["profiles"][a.profile].get("tool", "wcc386") == "wcc386":
        std = {"_TEXT", "CONST", "CONST2", "_DATA", "_BSS", "$$SYMBOLS", "$$TYPES"}
        odd = sorted({x.name for x in mod.segments if x and x.name not in std})
        if odd:  # e.g. #pragma data_seg tricks to force placement: not how the game was built
            res["problems"].append(f"non-standard segments in a C object: {odd}")
    own = {n for n, *_ in mod.publics}
    check_bindings(res, man, own)
    # internal consistency: symbols defined in this object must sit at the matching offset
    for off, name in ext:
        if name in res["bindings"] and c0 <= off < c1:
            want = f"1:{a0 + off - c0:x}"
            if res["bindings"][name] != want:
                res["problems"].append(f"local symbol {name} bound to {res['bindings'][name]} but lies at {want}")
    segkey = "seg:" + mod.segments[si].name
    if segkey in res["bindings"] and res["bindings"][segkey] != f"1:{(a0 - c0) & 0xFFFFFFFF:x}":
        res["problems"].append(f"{segkey} bound to {res['bindings'][segkey]}, expected 1:{(a0 - c0) & 0xFFFFFFFF:x}")
    res["verdict"] = "EXACT" if not res["problems"] else "DIFF"
    res["diff"] = instruction_diff(cand, orig, a0, masked) if res["verdict"] != "EXACT" else None
    res["source"] = str(src)
    res["source_sha256"] = hashlib.sha256(src.read_bytes()).hexdigest()
    res["profile"] = a.profile
    res["symbols"] = [{"name": n, "off": hex(o)} for o, n in ext]
    out = Path(a.json) if a.json else outdir / "result.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(res, indent=1))
    d = res["diff"]
    line = f"{res['verdict']} {tag} orig {res['orig_range'][0]}..{res['orig_range'][1]} size {res['cand_size']}/{res['orig_size']}"
    if d:
        line += f" insns {d['equal_insns']}/{d['orig_insns']} equal, first diff {d['first_diff_insn']}"
    print(line)
    for p in res["problems"][:8]:
        print("  -", p)
    if d:
        for isl in d["islands"][:4]:
            print(f"  [{isl['op']}] orig: {' | '.join(isl['orig'][:3])}")
            print(f"  {' ' * (len(isl['op']) + 2)} cand: {' | '.join(isl['cand'][:3])}")
    if res["new_bindings"]:
        print("  bindings:", ", ".join(f"{k}={v}" for k, v in list(res["new_bindings"].items())[:10]))
    print(f"  json: {out}")
    return 0 if res["verdict"] == "EXACT" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
