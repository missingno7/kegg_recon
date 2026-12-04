"""Bootstrap from v1.1: compile the v1.1 reconstruction (src/*.c) with a v4.0 build's compiler and search every
function in that v4.0 build.

    python ke4/tools/v11scan.py dos [--flags "-3s -s"]      # Watcom 10.0a -> v4.0 DOS KE.EXE
    python ke4/tools/v11scan.py w32 [--flags "-O2"]         # Borland C++ 5.0 -> v4.0 WKE32.EXE

A hit is a v1.1 function whose code, rebuilt by the v4.0 toolchain, occurs in the v4.0 executable under the strict
rules of ke4/tools/dos.py (DOS) or the masked search of ke4/tools/pescan.py plus relocation agreement (Win32):
evidence that the v1.1 source of that function survives unchanged into v4.0. Results: build/ke4/v11scan_<target>.json.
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
sys.path.insert(0, str(HERE))
import omf  # noqa: E402

MIN_SIZE = 12


def functions(m):
    """[(name, segment index, offset, size)] for every (local or public) symbol in a code segment."""
    out = []
    by_seg = {}
    for n, si, o, local in m.publics:
        if si and m.segments[si].cls.upper() == "CODE":
            by_seg.setdefault(si, []).append((o, n))
    for si, syms in by_seg.items():
        syms.sort()
        for i, (o, n) in enumerate(syms):
            end = syms[i + 1][0] if i + 1 < len(syms) else m.segments[si].size
            out.append((n, si, o, end - o))
    return out


def compile_dos(src: Path, flags):
    import dos
    import dosrun
    work = ROOT / "build/ke4/wcc" / uuid.uuid4().hex[:12]
    work.mkdir(parents=True)
    try:
        for h in (ROOT / "src").glob("*.h"):
            shutil.copyfile(h, work / h.name)
        shutil.copyfile(src, work / src.name)
        install = dos.manifest()["toolchain_dos"]["install"]
        r = dosrun.run("wcc386", [*flags, f"-i={ROOT / 'include'}", "-fo=cand.obj", src.name],
                       install=install, cwd=work)
        obj = work / "cand.obj"
        return r.out, (obj.read_bytes() if r.rc == 0 and obj.exists() else None)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def compile_w32(src: Path, flags):
    import bcc
    work = ROOT / "build/ke4/v11w32" / uuid.uuid4().hex[:12]
    work.mkdir(parents=True)
    try:
        for h in (ROOT / "src").glob("*.h"):
            shutil.copyfile(h, work / h.name)
        shutil.copyfile(src, work / src.name)
        r = bcc.compile_c(work / src.name, [*flags, f"-I{HERE / 'bcshim'};{work}"], work / "cand.obj")
        return r.out, (r.obj.read_bytes() if r.obj else None)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def scan_w32_factory():
    import libscan
    import pe as pemod
    from ke4check import require_original
    img = pemod.PE(ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE")
    require_original(img)
    code = img.section("CODE")
    relocs = {r - code.rva for r in img.relocs if code.contains(r)}

    def scan(m, si, off, size):
        seg = m.segments[si]
        pat = bytes(seg.data[off:off + size])
        fix = [f for f in m.fixups if f.seg == si and off <= f.off < off + size]
        mask = bytearray(b"\x01" * size)
        for f in fix:
            for k in range(f.size()):
                if 0 <= f.off - off + k < size:
                    mask[f.off - off + k] = 0
        absf = {f.off - off for f in fix if not f.self_rel}
        relf = {f.off - off for f in fix if f.self_rel}
        hits = []
        for h in libscan.find_masked(code.data, pat, bytes(mask), min_anchor=4):
            inside = {o - h for o in relocs if h <= o < h + size}
            if inside == absf and not (relf & inside):
                hits.append((code.rva + h, {}))
        return hits
    return scan


def main(argv):
    target = argv[1]
    flags = shlex.split(argv[argv.index("--flags") + 1]) if "--flags" in argv else None
    if target == "dos":
        import dos
        flags = flags if flags is not None else dos.manifest()["profiles"]["dos"]["flags"]
        tgt = dos.dos_target()
        scan = lambda m, si, off, size: dos.scan_function(tgt, m, si, off, size)  # noqa: E731
        compile_ = compile_dos
    elif target == "w32":
        import bcc
        flags = flags if flags is not None else bcc.profile_flags("game")
        scan = scan_w32_factory()
        compile_ = compile_w32
    else:
        raise SystemExit("target: dos | w32")
    results, totals = [], {"FOUND": 0, "AMBIGUOUS": 0, "ABSENT": 0, "small": 0}
    found_bytes = 0
    for src in sorted((ROOT / "src").glob("*.c")):
        out, objdata = compile_(src, flags)
        if objdata is None:
            results.append({"unit": src.name, "error": out.strip()[-400:]})
            print(f"{src.name:12s} COMPILE-ERROR", flush=True)
            continue
        found = []
        for m in omf.parse_object(objdata):
            for name, si, off, size in functions(m):
                if size < MIN_SIZE:
                    totals["small"] += 1
                    continue
                hits = scan(m, si, off, size)
                verdict = "FOUND" if len(hits) == 1 else ("AMBIGUOUS" if hits else "ABSENT")
                totals[verdict] += 1
                if hits:
                    found.append({"name": name, "size": size, "verdict": verdict,
                                  "at": [hex(h) for h, _ in hits[:4]]})
                    if verdict == "FOUND":
                        found_bytes += size
        results.append({"unit": src.name, "found": found})
        print(f"{src.name:12s} {sum(1 for f in found if f['verdict'] == 'FOUND'):3d} found "
              f"{', '.join(f['name'] for f in found if f['verdict'] == 'FOUND')[:150]}", flush=True)
    out_path = ROOT / f"build/ke4/v11scan_{target}.json"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps({"flags": flags, "totals": totals, "units": results}, indent=1))
    print(f"# {target} {' '.join(flags)}: {totals['FOUND']} found ({found_bytes} bytes), {totals['AMBIGUOUS']} "
          f"ambiguous, {totals['ABSENT']} absent, {totals['small']} below {MIN_SIZE} bytes -> {out_path}")


if __name__ == "__main__":
    main(sys.argv)
