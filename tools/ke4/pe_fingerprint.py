"""Fingerprint the toolchain of a Win32 PE (WKE32.EXE): all imports by DLL, toolchain strings, C++ runtime traces.

    python tools/ke4/pe_fingerprint.py [assets/KE4CD/unpacked/com/WKE32.EXE]
"""
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE"
d = path.read_bytes()
pe = int.from_bytes(d[0x3C:0x40], "little")
nsec, stamp = struct.unpack_from("<HI", d, pe + 6)
optsize, = struct.unpack_from("<H", d, pe + 20)
opt = pe + 24
lmaj, lmin = d[opt + 2], d[opt + 3]
osmaj, osmin, imaj, imin, ssmaj, ssmin = struct.unpack_from("<HHHHHH", d, opt + 40)
print(f"{path.name}: linker {lmaj}.{lmin}, OS {osmaj}.{osmin}, image {imaj}.{imin}, subsystem version {ssmaj}.{ssmin}, "
      f"timestamp field {stamp:#010x}")
stub = re.sub(rb"[^\x20-\x7e]", b".", d[0x40:pe]).decode()[:120]
print(f"DOS stub: {stub!r}")
secs = []
sec = opt + optsize
for i in range(nsec):
    name, vs, va, rs, raw = struct.unpack_from("<8sIIII", d, sec + 40 * i)
    secs.append((name.rstrip(b"\0").decode(), vs, va, rs, raw))


def r2o(r):
    for n, vs, va, rs, raw in secs:
        if va <= r < va + max(vs, rs):
            return raw + r - va
    return None


imp, = struct.unpack_from("<I", d, opt + 104)
o = r2o(imp)
while o is not None:
    ilt, _, _, name_rva, iat = struct.unpack_from("<IIIII", d, o)
    if name_rva == 0:
        break
    n = r2o(name_rva)
    dll = d[n:d.index(b"\0", n)].decode()
    t = r2o(ilt or iat)
    funcs = []
    while t is not None:
        v, = struct.unpack_from("<I", d, t)
        if v == 0:
            break
        if v & 0x80000000:
            funcs.append(f"#{v & 0xffff}")
        else:
            h = r2o(v)
            funcs.append(d[h + 2:d.index(b"\0", h + 2)].decode())
        t += 4
    print(f"{dll} ({len(funcs)}): {', '.join(funcs)}")
    o += 20
exp, = struct.unpack_from("<I", d, opt + 96)
if exp:
    e = r2o(exp)
    nm = r2o(struct.unpack_from("<I", d, e + 12)[0])
    print("export directory name:", d[nm:d.index(b"\0", nm)].decode(), "names:", struct.unpack_from("<I", d, e + 24)[0])
pats = [rb"Borland[^\0]{0,60}", rb"Turbo[^\0]{0,40}", rb"BCC32[^\0]{0,30}", rb"CW32[^\0]{0,20}", rb"cw32\d*[^\0]{0,20}",
        rb"__CPPdebugHook", rb"__DebuggerHookData", rb"fastcall", rb"@\$x[pt]\$[^\0]{0,40}", rb"xmsg", rb"xalloc",
        rb"Bad_cast|Bad_typeid", rb"Abnormal program termination", rb"Floating point[^\0]{0,30}", rb"_matherr",
        rb"Null pointer assignment", rb"OWL[^\0]{0,20}", rb"BWCC[^\0]{0,10}", rb"Version \d[^\0]{0,30}",
        rb"Copyright 19\d\d[^\0]{0,40}", rb"\.cpp|\.CPP", rb"\.c\b|\.C\b"]
for p in pats:
    hits = list(re.finditer(p, d))
    if hits:
        s = re.sub(rb"[^\x20-\x7e]", b".", hits[0].group()).decode()[:70]
        print(f"  {p.decode()[:28]:30s} x{len(hits):<4d} {s}")
