"""Survey: which v1.1 functions occur (fixup/call-masked) in the v4.0 code object."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import le  # noqa: E402

man = json.loads((ROOT / "manifest.json").read_text())
L1 = le.LE(ROOT / "assets/KE11/KE.EXE")
L4 = le.LE(ROOT / "assets/KE4/KE.EXE")
code1 = L1.object_bytes(L1.objects[0])
code4 = L4.object_bytes(L4.objects[0])
fix1 = {off for obj, off, kind, tgt in L1.resolved_fixups() if obj == 1}

def pattern(start, end):
    b = code1[start:end]
    mask = [False] * len(b)
    for i in range(len(b)):
        if start + i in fix1:
            for k in range(4):
                if i + k < len(b):
                    mask[i + k] = True
    for i in range(len(b) - 4):  # rel32 call/jmp operands (crude: opcode byte E8/E9 not already masked)
        if b[i] in (0xE8, 0xE9) and not mask[i]:
            tgt = start + i + 5 + int.from_bytes(b[i + 1:i + 5], "little", signed=True)
            if 0 <= tgt < len(code1) and not (start <= tgt < end):
                for k in range(1, 5):
                    mask[i + k] = True
    out = b"".join(b"." if m else re.escape(bytes([c])) for c, m in zip(b, mask))
    return re.compile(out, re.S), sum(mask), len(b)

rows = []
for f in man["functions"]:
    if f.get("object", 1) != 1:
        continue
    s, e = int(f["start"], 16), int(f["end"], 16)
    if e - s < 8:
        continue
    pat, masked, n = pattern(s, e)
    hits = [m.start() for m in pat.finditer(code4)]
    rows.append({"name": f.get("name"), "start": f["start"], "size": n, "masked": masked,
                 "hits": [hex(h) for h in hits[:3]], "nhits": len(hits)})
found = [r for r in rows if r["nhits"]]
print(f"{len(found)}/{len(rows)} v1.1 functions found verbatim (fixup/call-masked) in v4.0; "
      f"{sum(r['size'] for r in found)}/{sum(r['size'] for r in rows)} bytes")
(ROOT / "build" / "ke4survey").mkdir(parents=True, exist_ok=True)
(ROOT / "build" / "ke4survey" / "shared.json").write_text(json.dumps(rows, indent=1))
for r in sorted(rows, key=lambda r: -r["size"])[:15]:
    print(f"{r['size']:6d} {'FOUND ' if r['nhits'] else 'absent'} {r['name']}")
