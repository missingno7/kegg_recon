"""Copy the Krypton Egg files of the v4.0 CD (E:) into assets/KE4CD/ and unpack the gzip'd ones.

assets/KE4CD/cd/        byte-exact copy: E:/krypton/{com,share}/cdrom/* and the CD-root installer files
assets/KE4CD/unpacked/  {com,share}/<name>: every *_ file gunzipped to its stored name, plus ke.rsc
Every copy is verified by SHA-256 against the source; a SHA256SUMS file is written for both trees.
"""
import gzip
import hashlib
import shutil
from pathlib import Path

SRC = Path("E:/")
ROOT = Path(__file__).resolve().parents[2]
DST = ROOT / "assets" / "KE4CD"
ROOT_FILES = ("autorun.inf", "setup.nfo", "dossetup.exe", "winsetup.exe", "install.bmp")


def sha(p_or_bytes):
    data = p_or_bytes if isinstance(p_or_bytes, bytes) else Path(p_or_bytes).read_bytes()
    return hashlib.sha256(data).hexdigest()


sums = []
cd = DST / "cd"
for name in ROOT_FILES:
    s = SRC / name
    d = cd / name
    d.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(s, d)
    assert sha(s) == sha(d), name
    sums.append((sha(d), d.relative_to(DST)))
for ed in ("com", "share"):
    for s in sorted((SRC / "krypton" / ed / "cdrom").iterdir()):
        d = cd / "krypton" / ed / "cdrom" / s.name
        d.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(s, d)
        assert sha(s) == sha(d), s
        sums.append((sha(d), d.relative_to(DST)))

for ed in ("com", "share"):
    for s in sorted((cd / "krypton" / ed / "cdrom").iterdir()):
        raw = s.read_bytes()
        if s.name.endswith("_") and raw[:2] == b"\x1f\x8b":
            # the gzip header stores the original file name (FNAME); fall back to the 8.3 guess
            name = None
            if raw[3] & 0x08:
                end = raw.index(b"\0", 10)
                name = raw[10:end].decode("latin-1").upper()
            data = gzip.decompress(raw)
            name = name or s.name
        elif s.name.lower() == "ke.rsc":
            data, name = raw, s.name
        else:
            continue
        d = DST / "unpacked" / ed / name
        d.parent.mkdir(parents=True, exist_ok=True)
        d.write_bytes(data)
        sums.append((sha(data), d.relative_to(DST)))

(DST / "SHA256SUMS").write_text("".join(f"{h}  {p.as_posix()}\n" for h, p in sums))
print(f"{len(sums)} files; {sum(1 for _, p in sums if p.parts[0] == 'cd')} copied byte-exact, "
      f"{sum(1 for _, p in sums if p.parts[0] == 'unpacked')} unpacked")
for h, p in sums:
    if p.parts[0] == "unpacked" and p.suffix.upper() in (".EXE", ".DLL", ".RSC"):
        print(f"  {h[:16]}  {(DST / p).stat().st_size:9d}  {p.as_posix()}")
