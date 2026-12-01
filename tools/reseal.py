"""Supervisor tool: accept byte-neutral source edits (moves, headers, comments) made directly in src/ and asm/.

    python tools/reseal.py [--move OLD=NEW ...] [--fresh]

Transaction:
  1. snapshot manifest.json;
  2. apply each --move (git mv OLD NEW; every manifest "src" equal to OLD becomes NEW);
  3. re-record src_sha256 of every unit/function source and the hashes of all shared headers (src/*.h);
  4. run `validate.py --image` (plus --fresh when given): every unit EXACT, whole image IDENTICAL, raw debt 0.
     On failure the manifest is restored and every move undone (edited file contents are left for inspection).

Nothing here changes expected bytes: the hashes are promotion seals, the verdict is still validate + image.
"""
from __future__ import annotations

import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def main(argv):
    moves = [a.split("=", 1) for a in (argv[i + 1] for i, x in enumerate(argv) if x == "--move")]
    fresh = "--fresh" in argv
    man_path = ROOT / "manifest.json"
    snapshot = man_path.read_bytes()
    man = json.loads(snapshot)
    done = []

    def undo(msg):
        for old, new in reversed(done):
            subprocess.run(["git", "mv", new, old], cwd=ROOT, check=True)
        man_path.write_bytes(snapshot)
        print(f"reseal: FAIL ({msg}); manifest restored, {len(done)} move(s) undone")
        return 1

    for old, new in moves:
        if not (ROOT / old).exists() or (ROOT / new).exists():
            return undo(f"bad move {old} -> {new}")
        subprocess.run(["git", "mv", old, new], cwd=ROOT, check=True)
        done.append((old, new))
        for e in [*man.get("units", []), *man.get("functions", [])]:
            if e.get("src") == old:
                e["src"] = new
    for e in [*man.get("units", []), *man.get("functions", [])]:
        if e.get("src") and (ROOT / e["src"]).exists():
            e["src_sha256"] = sha(ROOT / e["src"])
    headers = {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted((ROOT / "src").glob("*.h"))}
    if headers:
        man["headers"] = headers
    else:
        man.pop("headers", None)
    man_path.write_text(json.dumps(man, indent=1) + "\n", newline="\n")
    cmd = [sys.executable, str(ROOT / "tools" / "validate.py"), "--image", *(["--fresh"] if fresh else [])]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    print(r.stdout.strip())
    if r.returncode != 0:
        return undo("validate --image failed")
    print(f"reseal: PASS ({len(done)} move(s), {len(headers)} header(s))")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
