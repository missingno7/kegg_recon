"""Compare the CD's DOS KE.EXE with assets/KE4, and summarise the Win32 PE (linker, sections, imports, runtime)."""
import re
import struct
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / "build" / "ke4cd"
ROOT = Path(__file__).resolve().parents[2]

cd = (OUT / "com/KE.EXE").read_bytes()
inst = (ROOT / "assets/KE4/KE.EXE").read_bytes()
diff = [i for i in range(min(len(cd), len(inst))) if cd[i] != inst[i]]
print(f"CD com KE.EXE vs assets/KE4/KE.EXE: {len(diff)} differing bytes")
if diff:
    runs = []
    for i in diff:
        if runs and i <= runs[-1][1] + 1:
            runs[-1][1] = i
        else:
            runs.append([i, i])
    for a, b in runs[:12]:
        print(f"  [{a:#x},{b + 1:#x}) cd={cd[a:b + 1][:24].hex(' ')}  installed={inst[a:b + 1][:24].hex(' ')}")
        ctx = re.sub(rb"[^\x20-\x7e]", b".", inst[max(0, a - 24):b + 25]).decode()
        print(f"     context: {ctx}")


def pe_summary(path):
    d = path.read_bytes()
    pe = int.from_bytes(d[0x3C:0x40], "little")
    machine, nsec, stamp, _, _, optsize, chars = struct.unpack_from("<HHIIIHH", d, pe + 4)
    opt = pe + 24
    magic, lmaj, lmin = struct.unpack_from("<HBB", d, opt)
    entry, = struct.unpack_from("<I", d, opt + 16)
    base, = struct.unpack_from("<I", d, opt + 28)
    subsys, = struct.unpack_from("<H", d, opt + 68)
    print(f"{path.name}: machine {machine:#x} sections {nsec} timestamp {stamp:#x} linker {lmaj}.{lmin} "
          f"image base {base:#x} entry {entry:#x} subsystem {subsys}")
    sec = opt + optsize
    secs = []
    for i in range(nsec):
        name, vsize, va, rsize, raw = struct.unpack_from("<8sIIII", d, sec + 40 * i)
        secs.append((name.rstrip(b"\0").decode(), vsize, va, rsize, raw))
        print(f"   {secs[-1][0]:8s} vsize {vsize:#8x} va {va:#8x} raw {rsize:#8x}")
    imp_rva, = struct.unpack_from("<I", d, opt + 104)

    def rva2off(r):
        for n, vs, va, rs, raw in secs:
            if va <= r < va + max(vs, rs):
                return raw + r - va
        return None
    o = rva2off(imp_rva)
    dlls = []
    while o is not None:
        ilt, _, _, name_rva, iat = struct.unpack_from("<IIIII", d, o)
        if name_rva == 0:
            break
        n = rva2off(name_rva)
        dlls.append(d[n:d.index(b"\0", n)].decode())
        o += 20
    print("   imports:", ", ".join(dlls))
    for kw in (rb"WATCOM[^\0]{0,70}", rb"Microsoft[^\0]{0,60}", rb"Borland[^\0]{0,60}", rb"Version [^\0]{0,40}",
               rb"Copyright[^\0]{0,40}", rb"MSVCRT|CRTDLL|cw32|clib3"):
        m = re.search(kw, d)
        if m:
            print("   string:", re.sub(rb"[^\x20-\x7e]", b".", m.group()).decode()[:100])


pe_summary(OUT / "com/WKE32.EXE")
