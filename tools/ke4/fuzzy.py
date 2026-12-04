"""Survey: share of each v1.1 function's unmasked 8-byte grams present anywhere in the v4.0 code object,
plus a prologue/codegen fingerprint of both executables."""
import json
import sys
from collections import Counter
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
masked1 = set()
for o in fix1:
    masked1.update(range(o, o + 4))
for i in range(len(code1) - 5):
    if code1[i] in (0xE8, 0xE9) and i not in masked1:
        masked1.update(range(i + 1, i + 5))

N = 8
grams4 = {code4[i:i + N] for i in range(len(code4) - N)}
rows = []
for f in man["functions"]:
    if f.get("object", 1) != 1:
        continue
    s, e = int(f["start"], 16), int(f["end"], 16)
    tot = hit = 0
    for i in range(s, e - N):
        if any(j in masked1 for j in range(i, i + N)):
            continue
        tot += 1
        hit += code1[i:i + N] in grams4
    if tot >= 20:
        rows.append((hit / tot, e - s, f.get("name"), f.get("kind", "")))
rows.sort()
buckets = Counter()
for r, size, name, kind in rows:
    buckets[min(9, int(r * 10))] += size
print("bytes of v1.1 functions by share of their 8-grams found in v4.0 (decile: bytes)")
for d in range(10):
    print(f"  {d * 10:3d}-{d * 10 + 9:3d}%: {buckets[d]}")
print("best-matching functions:")
for r, size, name, kind in rows[-12:]:
    print(f"  {r:5.2f} {size:6d} {name}")
print("worst large functions:")
for r, size, name, kind in sorted(rows, key=lambda x: (x[0], -x[1]))[:6]:
    print(f"  {r:5.2f} {size:6d} {name}")

def fingerprint(code):
    c = Counter()
    for i in range(len(code) - 3):
        c[code[i:i + 3]] += 1
    return c

for label, code in (("v1.1", code1), ("v4.0", code4)):
    c = Counter()
    # common Watcom -s prologue/epilogue fragments
    for name, pat in (("push ebp; mov ebp,esp (55 89 e5)", b"\x55\x89\xe5"),
                      ("sub esp,imm8 (83 ec)", b"\x83\xec"),
                      ("push ebx;push ecx;push edx (53 51 52)", b"\x53\x51\x52"),
                      ("push ecx;push esi;push edi (51 56 57)", b"\x51\x56\x57"),
                      ("call __CHK (e8 .. after push eax=50 b8)", b"\xb8"),
                      ("ret (c3)", b"\xc3"), ("leave (c9)", b"\xc9")):
        c[name] = code.count(pat)
    print(label, len(code), dict(c))
