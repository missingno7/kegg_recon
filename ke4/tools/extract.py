"""Unpack the gzip'd executables from the Krypton Egg 4.0 CD (E:/krypton/{com,share}/cdrom) for inspection."""
import gzip
import hashlib
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / "build" / "ke4cd"
NAMES = ("KE.EX_", "WKE.EX_", "WKE32.EX_", "WING32.DL_", "WSETUP32.EX_", "WDRIVERS.EX_", "DDRIVERS.EX_")


def header(data):
    if data[:2] != b"MZ":
        return data[:4]
    off = int.from_bytes(data[0x3C:0x40], "little")
    return data[off:off + 2] if off + 2 <= len(data) else b"?"


for ed in ("com", "share"):
    d = OUT / ed
    d.mkdir(parents=True, exist_ok=True)
    for name in NAMES:
        src = Path("E:/krypton") / ed / "cdrom" / name
        if not src.exists():
            continue
        data = gzip.decompress(src.read_bytes())
        dst = d / (name[:-1] + ("E" if name.endswith("EX_") else "L"))
        dst.write_bytes(data)
        print(f"{ed:5s} {dst.name:13s} {len(data):8d}  sha256 {hashlib.sha256(data).hexdigest()[:16]}  "
              f"new-header {header(data)}")
k4 = (Path(__file__).resolve().parents[2] / "assets/KE4/KE.EXE").read_bytes()
print(f"assets/KE4/KE.EXE {len(k4)} sha256 {hashlib.sha256(k4).hexdigest()[:16]}")
