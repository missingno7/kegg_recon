"""Regression gate: freshly rebuild and re-verify every 'matching' function in manifest.json.

    python tools/validate.py [--quiet] [-j N] [--host dosbox] [--image [--fresh]]
        # --image: also the whole-image WLINK build (tools/image.py --mode canonical)
        # --fresh: the image build reads no object cache, every object is compiled in this run (the freeze gate:
        #          python tools/validate.py --image --fresh)

Also checks manifest consistency: sorted non-overlapping extents, source hashes, unique names.
Exit status 0 only if everything that is claimed still verifies EXACT.
"""
from __future__ import annotations

import hashlib
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main(argv):
    quiet = "--quiet" in argv
    jobs = int(argv[argv.index("-j") + 1]) if "-j" in argv else 8
    host = argv[argv.index("--host") + 1] if "--host" in argv else "nt"
    man = json.loads((ROOT / "manifest.json").read_text())
    fns = man.get("functions", [])
    errors = []
    names = [f["name"] for f in fns]
    if len(set(names)) != len(names):
        errors.append("duplicate function names")
    prev = (0, -1)
    for f in sorted(fns, key=lambda f: (f.get("object", 1), int(f["start"], 16))):
        s, e, ob = int(f["start"], 16), int(f["end"], 16), f.get("object", 1)
        if ob == prev[0] and s < prev[1]:
            errors.append(f"overlap at {f['name']} {f['start']}")
        prev = (ob, e)
    todo = [f for f in fns if f.get("status") == "matching" and not f.get("unit")]
    units = man.get("units", [])
    for u in units:
        if hashlib.sha256((ROOT / u["src"]).read_bytes()).hexdigest() != u.get("src_sha256"):
            errors.append(f"unit {u['id']}: source changed since promotion")
    # shared project headers (src/*.h) are compile inputs of every C unit: each must be recorded with its hash
    recorded = man.get("headers", {})
    present = {p.relative_to(ROOT).as_posix() for p in (ROOT / "src").glob("*.h")}
    for h in sorted(present | set(recorded)):
        if h not in recorded:
            errors.append(f"header {h}: not recorded in manifest.json headers")
        elif h not in present:
            errors.append(f"header {h}: recorded but missing")
        elif hashlib.sha256((ROOT / h).read_bytes()).hexdigest() != recorded[h]:
            errors.append(f"header {h}: changed since promotion")
    for f in todo:
        src = ROOT / f["src"]
        if not src.exists():
            errors.append(f"{f['name']}: missing {f['src']}")
        elif hashlib.sha256(src.read_bytes()).hexdigest() != f.get("src_sha256"):
            errors.append(f"{f['name']}: source changed since promotion")

    def one(f):
        out = ROOT / "build" / "validate" / f"{f['name']}.json"
        cmd = [sys.executable, str(ROOT / "tools" / "check.py"), str(ROOT / f["src"]), f["name"],
               "--at", f["start"], "--end", f["end"], "--profile", f.get("profile", "game-c"), "--json", str(out), "--host", host]
        p = subprocess.run(cmd, capture_output=True, text=True)
        return f, p

    def unit(u):
        out = ROOT / "build" / "validate" / f"unit_{u['id']}.json"
        cmd = [sys.executable, str(ROOT / "tools" / "check.py"), str(ROOT / u["src"]), "--all", "--at", u["start"],
               "--end", u["end"], "--profile", u.get("profile", "game-c"), "--json", str(out), "--host", host,
               *[a for pl in u.get("place", []) for a in ("--place", pl)]]
        return u, subprocess.run(cmd, capture_output=True, text=True)

    uok = 0
    with ThreadPoolExecutor(jobs) as ex:
        for u, p in ex.map(unit, units):
            if p.returncode == 0 and p.stdout.startswith("EXACT"):
                uok += 1
            else:
                errors.append(f"unit {u['id']}: {p.stdout.strip().splitlines()[0] if p.stdout.strip() else p.stderr[:200]}")
    ok = 0
    with ThreadPoolExecutor(jobs) as ex:
        for f, p in ex.map(one, todo):
            if p.returncode == 0 and p.stdout.startswith("EXACT"):
                ok += 1
            else:
                errors.append(f"{f['name']}: {p.stdout.strip().splitlines()[0] if p.stdout.strip() else p.stderr.strip()[:200]}")
    code_bytes = sum(int(f["end"], 16) - int(f["start"], 16) for f in fns if f.get("status") == "matching")
    print(f"validate: {uok}/{len(units)} units + {ok}/{len(todo)} separate functions EXACT; "
          f"{sum(1 for f in fns if f.get('status') == 'matching')} functions, {code_bytes} bytes; {len(errors)} error(s)")
    for e in errors[: (20 if quiet else 200)]:
        print("  -", e)
    if "--image" in argv:
        fresh = "--fresh" in argv
        nerr = len(errors)
        rep = ROOT / "build" / "image" / "canonical" / "report.json"
        stamp = rep.stat().st_mtime_ns if rep.exists() else None
        p = subprocess.run([sys.executable, str(ROOT / "tools" / "image.py"), "--mode", "canonical",
                            *(["--fresh"] if fresh else [])], capture_output=True, text=True)
        first = (p.stdout.strip().splitlines() or p.stderr.strip().splitlines() or ["image.py produced no output"])[0]
        print(first)
        if p.returncode != 0:
            errors.append("whole image not identical: " + first)
        if rep.exists() and rep.stat().st_mtime_ns != stamp:
            r = json.loads(rep.read_text())
            acc = r.get("accounting", {}).get("total", {})
            oc = r.get("object_cache", {})
            print(f"image accounting: {acc}")
            print(f"image objects: {'FRESH' if oc.get('fresh') else 'cached'} ({oc.get('compiled')} compiled, "
                  f"{oc.get('hits')} verified cache hits)")
            if acc.get("raw", 0):  # the build is complete from sources: raw debt must never come back
                errors.append(f"whole image uses {acc['raw']} bytes of raw debt")
            if fresh and (not oc.get("fresh") or oc.get("hits")):
                errors.append(f"--fresh image build read the object cache: {oc}")
        elif p.returncode == 0:
            errors.append("image.py passed but wrote no new report.json")
        for e in errors[nerr:]:
            print("  -", e)
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
