"""libscan for Win32 PE images: find OMF library code segments (fixups masked) in a PE code section.

    python ke4/tools/pescan.py IMAGE.EXE LIB.LIB [...] [--section CODE] [--json OUT]

Same matching as tools/libscan.py (OMF fixup fields masked, anchored on the longest unmasked run); the haystack is
the named section's raw data instead of an LE object. A hit is evidence of library identity, not a proof.
"""
from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import libscan  # noqa: E402
import omf  # noqa: E402


def pe_section(path, name):
    d = Path(path).read_bytes()
    pe = int.from_bytes(d[0x3C:0x40], "little")
    nsec, = struct.unpack_from("<H", d, pe + 6)
    optsize, = struct.unpack_from("<H", d, pe + 20)
    sec = pe + 24 + optsize
    for i in range(nsec):
        sname, vs, va, rs, raw = struct.unpack_from("<8sIIII", d, sec + 40 * i)
        if sname.rstrip(b"\0").decode() == name:
            return d[raw:raw + rs], va
    raise SystemExit(f"{path}: no section {name}")


def scan(image, libs, section="CODE"):
    code, va = pe_section(image, section)
    results = []
    for lib in libs:
        for m in omf.load(lib):
            for si, seg in enumerate(m.segments):
                if not seg or seg.cls.upper() not in ("CODE",) or seg.size == 0:
                    continue
                pat, mask = libscan.masked_pattern(m, si)
                hits = libscan.find_masked(code, pat, mask)
                results.append({"lib": Path(lib).name, "module": m.name, "seg": seg.name, "size": seg.size,
                                "hits": [va + h for h in hits],
                                "publics": [n for n, s, o, _ in m.publics if s == si]})
    return results


def main(argv):
    args = [a for a in argv[1:] if not a.startswith("--")]
    out = None
    section = "CODE"
    if "--json" in argv:
        out = argv[argv.index("--json") + 1]
        args.remove(out)
    if "--section" in argv:
        section = argv[argv.index("--section") + 1]
        args.remove(section)
    res = scan(args[0], args[1:], section)
    hit = [r for r in res if r["hits"]]
    for r in sorted(hit, key=lambda r: r["hits"][0]):
        print(f"{r['hits'][0]:06x} +{r['size']:<5x} {r['lib']}:{r['module']} {' '.join(r['publics'][:4])}"
              + (f"  (x{len(r['hits'])})" if len(r["hits"]) > 1 else ""))
    print(f"# {len(hit)}/{len(res)} code segments found; {sum(r['size'] for r in hit)} bytes")
    if out:
        Path(out).write_text(json.dumps(res, indent=1))


if __name__ == "__main__":
    main(sys.argv)
