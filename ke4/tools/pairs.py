"""Pair Win32 functions with their DOS counterparts through the strings both builds reference.

    python ke4/tools/pairs.py [--out build/ke4/pairs.json]

For every NUL-terminated string (>= 6 printable chars) that occurs exactly once in each build's data, the Win32
code locations referencing it (relocated 32-bit values equal to its VA, inside CODE) are mapped to their containing
function (build/ke4/inventory.json), the DOS code locations (LE fixups targeting its data-object offset) are kept
as code-object offsets. A pair is a Win32 function with the DOS code offsets of all strings it references; DOS
offsets of one Win32 function that lie close together (< 0x800 apart) identify its DOS counterpart's region.
Evidence for planning (which functions to lift and check on both oracles), not a verifier.
"""
from __future__ import annotations

import bisect
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(HERE))
import le as lemod  # noqa: E402
import pe as pemod  # noqa: E402


def cstrings(blob, minlen=6):
    """{bytes: [offsets]} of NUL-terminated printable strings."""
    out = defaultdict(list)
    for m in re.finditer(rb"[\x20-\x7e\x80-\xff]{%d,}\x00" % minlen, blob):
        s = m.group()[:-1]
        if re.search(rb"[A-Za-z]{3}", s):
            out[s].append(m.start())
    return out


def main(argv):
    out_path = Path(argv[argv.index("--out") + 1]) if "--out" in argv else ROOT / "build/ke4/pairs.json"
    inv = json.loads((ROOT / "build/ke4/inventory.json").read_text())
    starts = sorted(int(f["start"], 16) for f in inv["functions"])
    w = pemod.PE(ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE")
    L = lemod.LE(ROOT / "assets/KE4CD/unpacked/com/KE.EXE")
    wdata = w.section("DATA")
    ws = cstrings(wdata.data)
    ds = cstrings(L.object_bytes(L.objects[1]))
    common = {s for s in ws if len(ws[s]) == 1 and len(ds.get(s, [])) == 1}
    # Win32: relocated values pointing at a common string
    wva = {w.image_base + wdata.rva + ws[s][0]: s for s in common}
    code = w.section("CODE")
    wrefs = defaultdict(list)
    for r in w.relocs:
        if code.contains(r):
            v = w.u32(r)
            if v in wva:
                f = starts[bisect.bisect_right(starts, r) - 1]
                wrefs[wva[v]].append(f)
    # DOS: fixups from code to the string
    doff = {ds[s][0]: s for s in common}
    drefs = defaultdict(list)
    for obj, o, kind, t in L.resolved_fixups():
        if obj == 1 and t.get("obj") == 2 and t.get("off") in doff:
            drefs[doff[t["off"]]].append(o)
    pairs = defaultdict(lambda: {"strings": [], "dos": []})
    for s in common:
        if s in wrefs and s in drefs and len(set(wrefs[s])) == 1:
            f = wrefs[s][0]
            pairs[f]["strings"].append(s.decode("latin-1")[:60])
            pairs[f]["dos"].extend(drefs[s])
    result = []
    for f, p in sorted(pairs.items()):
        d = sorted(set(p["dos"]))
        tight = d and (d[-1] - d[0] < 0x800)
        result.append({"win32": hex(f), "dos_refs": [hex(x) for x in d], "consistent": bool(tight),
                       "strings": p["strings"][:4]})
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(result, indent=1))
    game = [f for f in inv["functions"] if f["kind"] == "game"]
    ok = [r for r in result if r["consistent"]]
    print(f"{len(common)} strings unique in both builds; {sum(1 for s in common if s in wrefs)} referenced from "
          f"Win32 code, {sum(1 for s in common if s in drefs)} from DOS code")
    print(f"{len(result)} Win32 functions anchored to DOS code ({len(ok)} with all anchors within 0x800) "
          f"of {len(game)} game-kind functions -> {out_path}")


if __name__ == "__main__":
    main(sys.argv)
