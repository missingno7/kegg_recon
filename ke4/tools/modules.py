"""Estimate translation-unit boundaries in WKE32.EXE from data locality (evidence for planning).

    python ke4/tools/modules.py [--out build/ke4/modules.json]

Borland's linker concatenates each object's CODE and its initialized DATA in the same (link) order, and string
literals live in the defining object's DATA. So the DATA addresses a function references (relocated 32-bit values
inside the function pointing into initialized DATA) should grow, block by block, along the code: a unit boundary is
where a function's referenced data jumps past everything the current block has referenced. Each block lists its
functions, its DATA span, and the strings it references (names and messages hint at the module).
"""
from __future__ import annotations

import bisect
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import pe as pemod  # noqa: E402


def main(argv):
    out_path = Path(argv[argv.index("--out") + 1]) if "--out" in argv else ROOT / "build/ke4/modules.json"
    inv = json.loads((ROOT / "build/ke4/inventory.json").read_text())
    img = pemod.PE(ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE")
    data = img.section("DATA")
    d_lo, d_hi = img.image_base + data.rva, img.image_base + data.rva + data.raw_size  # initialized part
    funcs = [f for f in inv["functions"] if f["kind"] == "game"]
    starts = [int(f["start"], 16) for f in funcs]
    refs = {s: [] for s in starts}
    for r in img.relocs:
        i = bisect.bisect_right(starts, r) - 1
        if i < 0:
            continue
        f = funcs[i]
        if not (starts[i] <= r < starts[i] + f["size"]):
            continue
        v = img.u32(r)
        if d_lo <= v < d_hi:
            refs[starts[i]].append(v)

    def strings_at(vals):
        out = []
        for v in sorted(set(vals)):
            b = img.read(v - img.image_base, 48)
            m = re.match(rb"[\x20-\x7e]{5,}", b)
            if m and len(m.group()) < len(b) and b[len(m.group())] == 0:
                out.append(m.group().decode())
        return out

    blocks, cur = [], None
    for s in starts:
        vals = refs[s]
        lo = min(vals) if vals else None
        if cur is None:
            cur = {"funcs": [s], "data": list(vals)}
            continue
        if lo is not None and cur["data"] and lo > max(cur["data"]) + 0x40 and min(vals) >= max(cur["data"]):
            blocks.append(cur)
            cur = {"funcs": [s], "data": list(vals)}
        else:
            cur["funcs"].append(s)
            cur["data"].extend(vals)
    blocks.append(cur)
    out = []
    for b in blocks:
        out.append({"code": [hex(b["funcs"][0]), hex(b["funcs"][-1])], "functions": len(b["funcs"]),
                    "data": [hex(min(b["data"])), hex(max(b["data"]))] if b["data"] else None,
                    "strings": strings_at(b["data"])[:6]})
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(out, indent=1))
    print(f"{len(funcs)} game functions -> {len(out)} data-locality blocks -> {out_path}")
    for b in out[:60]:
        print(f"  {b['code'][0]:>8s}-{b['code'][1]:>8s} {b['functions']:3d} fn  data {b['data']}  {b['strings'][:2]}")


if __name__ == "__main__":
    main(sys.argv)
