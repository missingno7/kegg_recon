"""Function inventory of WKE32.EXE's CODE section (evidence for planning, not a verifier).

    python ke4/tools/inventory.py [--out build/ke4/inventory.json]

Function starts come from: the entry point, exports, rel32 call targets (linear disassembly by MinGW objdump, an
inspection aid only), relocated 32-bit values that point at a known prologue, and the Borland C++ 5.0 runtime
segments found by ke4/tools/pescan.py (which also name them). A function ends where the next one starts; trailing
fill is reported separately. Every start lists its evidence so doubtful ones can be reviewed.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import pe as pemod  # noqa: E402
import pescan  # noqa: E402

IMAGE = ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE"
OBJDUMP = Path("C:/msys64/mingw32/bin/objdump.exe")
RUNTIME = [Path("C:/tools/bc-5.0/LIB/C0W32.OBJ"), Path("C:/tools/bc-5.0/LIB/CW32.LIB")]
MIN_RUNTIME_MATCH = 24


def disassemble(img: pemod.PE, code: pemod.Section):
    """[(rva, bytes_hex, text)] for the CODE section by linear sweep."""
    out = subprocess.run([str(OBJDUMP), "-d", "-M", "intel", "-j", code.name, str(img.path)],
                         capture_output=True, text=True, check=True).stdout
    rows = []
    for line in out.splitlines():
        m = re.match(r"\s+([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)", line)
        if m:
            rows.append((int(m.group(1), 16) - img.image_base, m.group(2), m.group(3)))
    return rows


def main(argv):
    out_path = Path(argv[argv.index("--out") + 1]) if "--out" in argv else ROOT / "build/ke4/inventory.json"
    img = pemod.PE(IMAGE)
    code = img.section("CODE")
    lo, hi = code.rva, code.rva + code.raw_size
    starts = defaultdict(set)
    starts[img.entry].add("entry")
    for name, rva in img.exports.get("symbols", {}).items():
        if lo <= rva < hi:
            starts[rva].add(f"export:{name}")
    rows = disassemble(img, code)
    for rva, raw, text in rows:
        m = re.match(r"call\s+0x([0-9a-f]+)$", text)
        if m:
            t = int(m.group(1), 16) - img.image_base
            if lo <= t < hi:
                starts[t].add("call")
    prologue = {b"\x55\x8b\xec", b"\x53\x56\x57", b"\x55\x8b\xec\x83", b"\x53\x56"}
    for r in img.relocs:
        v = img.u32(r) - img.image_base
        if lo <= v < hi and img.read(v, 3) == b"\x55\x8b\xec":
            starts[v].add("reloc-ptr")
    lib = {}
    for res in pescan.scan(IMAGE, [str(p) for p in RUNTIME]):
        if res["size"] < MIN_RUNTIME_MATCH:
            continue  # tiny library segments (7-22 bytes) also match game code by coincidence
        for h in res["hits"]:
            lib[h] = {"size": res["size"], "module": res["module"], "lib": res["lib"],
                      "publics": res["publics"]}
            starts[h].add("runtime")
    order = sorted(starts)
    funcs = []
    for i, s in enumerate(order):
        e = order[i + 1] if i + 1 < len(order) else hi
        body = img.read(s, e - s)
        fill = len(body) - len(body.rstrip(b"\x90\xcc\x00"))
        f = {"start": hex(s), "end": hex(e), "size": e - s, "fill": fill, "evidence": sorted(starts[s])}
        if s in lib:
            f.update(kind="runtime", name=(lib[s]["publics"] or [lib[s]["module"]])[0], module=lib[s]["module"],
                     lib_size=lib[s]["size"])
        else:
            f["kind"] = "game"
            ex = [x.split(":", 1)[1] for x in starts[s] if x.startswith("export:")]
            if ex:
                f["name"] = ex[0]
        funcs.append(f)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps({"image": str(IMAGE.relative_to(ROOT).as_posix()), "code": [hex(lo), hex(hi)],
                                    "functions": funcs}, indent=1))
    rt = [f for f in funcs if f["kind"] == "runtime"]
    gm = [f for f in funcs if f["kind"] == "game"]
    print(f"{len(funcs)} function starts in CODE [{lo:#x},{hi:#x}): {len(rt)} runtime "
          f"({sum(f['size'] for f in rt)} bytes), {len(gm)} other ({sum(f['size'] for f in gm)} bytes); "
          f"{len(rows)} instructions decoded -> {out_path}")
    tail = sorted(int(f["start"], 16) for f in rt if int(f["start"], 16) != img.entry)
    if tail:
        print(f"runtime library code (after the startup module at {img.entry:#x}) spans [{tail[0]:#x},{hi:#x}): "
              f"game code is [{lo:#x},{tail[0]:#x}) minus the startup module")


if __name__ == "__main__":
    main(sys.argv)
