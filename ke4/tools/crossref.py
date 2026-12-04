"""Evidence: what the three builds share (strings and data blocks), and debug-info / name leaks.

    python ke4/tools/crossref.py

v11 = assets/KE11/KE.EXE (DOS, Watcom 10.0, reconstructed at the repository root), dos4 = the CD's DOS KE.EXE
(Watcom 10.0a), w32 = the CD's WKE32.EXE (Borland C++ 5.0).
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FILES = {"v11": ROOT / "assets/KE11/KE.EXE", "dos4": ROOT / "assets/KE4CD/unpacked/com/KE.EXE",
         "w32": ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE", "w16": ROOT / "assets/KE4CD/unpacked/com/WKE.EXE"}
data = {k: p.read_bytes() for k, p in FILES.items()}


def strings(b, n=6):
    return {m.group().decode("latin-1") for m in re.finditer(rb"[\x20-\x7e]{%d,}" % n, b)}


S = {k: strings(v) for k, v in data.items()}
print("== printable strings (>= 6 chars): count, and shared with each other")
for a in S:
    print(f"  {a:5s} {len(S[a]):6d}  " + "  ".join(f"&{b} {len(S[a] & S[b])}" for b in S if b != a))

game = S["w32"] & S["dos4"]
print(f"\n== w32 & dos4 shared strings: {len(game)}; samples:")
for s in sorted(game, key=len, reverse=True)[:12]:
    print("   ", s[:100])
print(f"\n== v11 & w32 shared strings: {len(S['v11'] & S['w32'])}; longest:")
for s in sorted(S["v11"] & S["w32"], key=len, reverse=True)[:12]:
    print("   ", s[:100])

print("\n== data blocks of v1.1 (64-byte windows with >= 8 distinct bytes, step 32) found in v4.0 builds")
v11 = data["v11"]
for k in ("dos4", "w32"):
    hit = tot = 0
    for i in range(0x20000, len(v11) - 64, 32):   # past most of the code: data and tables
        w = v11[i:i + 64]
        if len(set(w)) < 8:
            continue
        tot += 1
        if w in data[k]:
            hit += 1
    print(f"   {k}: {hit}/{tot} windows")

print("\n== debug information / symbol leaks")
for k, b in data.items():
    tail = b[-8:]
    marks = []
    if b"FB09" in b[-8:] or b"FB0A" in b[-8:] or b"FB09" in b[-16:]:
        marks.append("Borland TD32 debug signature at end")
    if b"\x02\x01\x57\x41\x54\x43\x4f\x4d" in b or b"WATCOM debug" in b:
        marks.append("Watcom debug signature")
    if re.search(rb"NB0[89]|NB1[01]", b[-16:]):
        marks.append("CodeView signature at end")
    srcnames = sorted({m.group().decode() for m in re.finditer(rb"[A-Za-z0-9_\\:]+\.(?:c|cpp|h|asm|C|CPP|H|ASM)\b", b)})
    print(f"  {k:5s} tail {tail.hex(' ')}  {marks or 'no debug signature'}")
    print(f"        source-file-like strings: {srcnames[:15]}{' ...' if len(srcnames) > 15 else ''}")
    funcy = sorted({m.group().decode() for m in re.finditer(rb"\(?[A-Z][A-Za-z0-9]*_[A-Za-z0-9_]{3,}\)?[:(]", b)})
    print(f"        function-name-like strings: {len(funcy)}: {funcy[:14]}")
