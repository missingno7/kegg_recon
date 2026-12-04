"""Minimal reader for 32-bit Windows PE images (Krypton Egg 4.0 for Win32, WKE32.EXE).

    python ke4/tools/pe.py [IMAGE]           # JSON summary: header, sections, imports, exports, relocations

Pure data: sections (name, RVA, sizes, bytes), base relocations (RVAs of 32-bit absolute fields), imports
(DLL -> [(name or #ordinal, IAT slot RVA)]), exports. Addresses are RVAs unless named `va` (RVA + image base).
"""
from __future__ import annotations

import json
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path


@dataclass
class Section:
    name: str
    rva: int
    vsize: int
    raw_off: int
    raw_size: int
    chars: int
    data: bytes = field(repr=False, default=b"")

    def contains(self, rva):
        return self.rva <= rva < self.rva + max(self.vsize, self.raw_size)


class PE:
    def __init__(self, path):
        self.path = Path(path)
        d = self.data = self.path.read_bytes()
        if d[:2] != b"MZ":
            raise ValueError(f"{path}: not an MZ image")
        pe = self.pe_off = int.from_bytes(d[0x3C:0x40], "little")
        if d[pe:pe + 4] != b"PE\0\0":
            raise ValueError(f"{path}: not a PE image")
        (self.machine, nsec, self.timestamp, _, _, optsize, self.characteristics) = struct.unpack_from(
            "<HHIIIHH", d, pe + 4)
        opt = pe + 24
        self.linker = (d[opt + 2], d[opt + 3])
        self.entry, = struct.unpack_from("<I", d, opt + 16)
        self.image_base, self.section_align, self.file_align = struct.unpack_from("<III", d, opt + 28)
        self.subsystem, = struct.unpack_from("<H", d, opt + 68)
        ndirs, = struct.unpack_from("<I", d, opt + 92)
        self.dirs = [struct.unpack_from("<II", d, opt + 96 + 8 * i) for i in range(min(ndirs, 16))]
        self.sections = []
        for i in range(nsec):
            name, vs, va, rs, raw = struct.unpack_from("<8sIIII", d, opt + optsize + 40 * i)
            chars, = struct.unpack_from("<I", d, opt + optsize + 40 * i + 36)
            self.sections.append(Section(name.rstrip(b"\0").decode("latin-1"), va, vs, raw, rs, chars,
                                         d[raw:raw + rs]))
        self.relocs = self._relocs()
        self.imports = self._imports()
        self.exports = self._exports()

    # -- addressing ------------------------------------------------------------------------------------------------
    def section(self, name):
        for s in self.sections:
            if s.name == name:
                return s
        raise KeyError(name)

    def section_at(self, rva):
        for s in self.sections:
            if s.contains(rva):
                return s
        return None

    def read(self, rva, n):
        s = self.section_at(rva)
        if s is None:
            raise ValueError(f"rva {rva:#x} not in any section")
        off = rva - s.rva
        b = s.data[off:off + n]
        return b + bytes(n - len(b))  # bss tail reads as zero

    def u32(self, rva):
        return struct.unpack("<I", self.read(rva, 4))[0]

    def cstr(self, rva):
        s = self.section_at(rva)
        off = rva - s.rva
        end = s.data.index(b"\0", off)
        return s.data[off:end].decode("latin-1")

    # -- directories -------------------------------------------------------------------------------------------------
    def _relocs(self):
        rva, size = self.dirs[5] if len(self.dirs) > 5 else (0, 0)
        out = []
        pos, end = rva, rva + size
        while pos < end:
            page, block = struct.unpack("<II", self.read(pos, 8))
            if block < 8:
                break
            for i in range((block - 8) // 2):
                e, = struct.unpack("<H", self.read(pos + 8 + 2 * i, 2))
                kind, off = e >> 12, e & 0xFFF
                if kind == 3:      # IMAGE_REL_BASED_HIGHLOW
                    out.append(page + off)
                elif kind != 0:    # 0 = padding
                    raise ValueError(f"unsupported relocation type {kind} at {page + off:#x}")
            pos += block
        return sorted(out)

    def _imports(self):
        rva, _ = self.dirs[1]
        out = {}
        pos = rva
        while rva:
            ilt, _, _, name_rva, iat = struct.unpack("<IIIII", self.read(pos, 20))
            if name_rva == 0:
                break
            dll = self.cstr(name_rva)
            entries, t, slot = [], ilt or iat, iat
            while True:
                v = self.u32(t)
                if v == 0:
                    break
                name = f"#{v & 0xFFFF}" if v & 0x80000000 else self.cstr(v + 2)
                entries.append((name, slot))
                t += 4
                slot += 4
            out[dll] = entries
            pos += 20
        return out

    def _exports(self):
        rva, _ = self.dirs[0]
        if not rva:
            return {}
        (_, _, _, _, name_rva, base, nfunc, nnames, funcs, names, ords) = struct.unpack("<IIHHIIIIIII",
                                                                                         self.read(rva, 40))
        out = {"name": self.cstr(name_rva), "symbols": {}}
        for i in range(nnames):
            n = self.cstr(self.u32(names + 4 * i))
            o, = struct.unpack("<H", self.read(ords + 2 * i, 2))
            out["symbols"][n] = self.u32(funcs + 4 * o)
        return out

    def summary(self):
        return {
            "file": self.path.name, "size": len(self.data), "machine": hex(self.machine),
            "timestamp": hex(self.timestamp), "linker": f"{self.linker[0]}.{self.linker[1]}",
            "image_base": hex(self.image_base), "entry": hex(self.entry), "subsystem": self.subsystem,
            "sections": [{"name": s.name, "rva": hex(s.rva), "vsize": hex(s.vsize), "raw_size": hex(s.raw_size),
                          "chars": hex(s.chars)} for s in self.sections],
            "relocations": len(self.relocs),
            "imports": {dll: [n for n, _ in e] for dll, e in self.imports.items()},
            "exports": self.exports,
        }


def main(argv):
    root = Path(__file__).resolve().parents[2]
    path = argv[1] if len(argv) > 1 else root / "assets/KE4CD/unpacked/com/WKE32.EXE"
    json.dump(PE(path).summary(), sys.stdout, indent=1)
    print()


if __name__ == "__main__":
    main(sys.argv)
