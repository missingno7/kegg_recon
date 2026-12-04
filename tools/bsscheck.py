"""Fast _BSS layout check for one C unit: compiled public offsets vs the original addresses (manifest symbols).

    python tools/bsscheck.py SRC.c [--profile P]

The unit check (check.py --all) verifies code and placed data; uninitialised data is only placed by the whole-image
link.  This compiles SRC once and compares every _BSS public's offset relative to the unit's lowest _BSS public with
the same relative offsets of the original symbols.  Exit 0 = same relative layout, 1 = differs (listed), 2 = no
_BSS publics with known original addresses.
"""
from __future__ import annotations

import argparse
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check  # noqa: E402
import omf  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("--profile", default=None)
    a = ap.parse_args(argv)
    src = Path(a.src).resolve()
    man = json.loads((ROOT / "manifest.json").read_text())
    prof = a.profile
    if prof is None:
        prof = next((u.get("profile", "game-c") for u in man["units"] if (ROOT / u["src"]).name == src.name), "game-c")
    syms = man.get("symbols", {})
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
        obj, _ = check.compile_candidate(src, prof, Path(td))
        mod = omf.parse_object(obj.read_bytes())[0]
    bss = [i for i, s in enumerate(mod.segments) if s and s.name.upper() == "_BSS"]
    pubs = {n: o for n, s, o, _ in mod.publics if s in bss}
    known = {n: int(syms[n].split(":")[1], 16) for n in pubs if n in syms and syms[n].startswith("3:")}
    if not known:
        print("no _BSS publics with known original addresses")
        return 2
    base_c = min(pubs[n] for n in known)
    base_o = min(known.values())
    bad = [(n, pubs[n] - base_c, known[n] - base_o) for n in sorted(known, key=known.get)
           if pubs[n] - base_c != known[n] - base_o]
    missing = sorted(set(pubs) - set(known))
    for n, c, o in bad:
        print(f"  {n}: compiled +{c:#x}, original +{o:#x}")
    if missing:
        print(f"  (no original address for: {', '.join(missing)})")
    print(f"{'BSS SAME' if not bad else 'BSS DIFF'} {src.name}: {len(known) - len(bad)}/{len(known)} publics at "
          f"original relative offsets")
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
