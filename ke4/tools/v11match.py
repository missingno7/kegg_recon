"""Bootstrap from v1.1 by similarity: which WKE32.EXE function most resembles each v1.1 function?

    python ke4/tools/v11match.py [--min 0.5]

Each v1.1 unit (src/*.c) is compiled by the pinned Borland C++ 5.0 (profile game, ke4/tools/bcshim for Watcom
headers); every function and every WKE32 game function (build/ke4/inventory.json) is disassembled (MinGW objdump,
an inspection aid) into normalised instructions (mnemonic + operand shapes: registers kept, numbers -> N,
memory -> [..]). Similarity = multiset Jaccard of instruction 3-grams; a match is reported with its score and the
runner-up's, so a clear winner (high score, wide margin) can seed names and drafts. Evidence, not a verifier:
an adapted draft must still pass ke4/tools/ke4check.py. Output: build/ke4/v11match.json.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(HERE))
import omf  # noqa: E402
import pe as pemod  # noqa: E402
from v11scan import compile_w32, functions  # noqa: E402

OBJDUMP = "C:/msys64/mingw32/bin/objdump.exe"
REG = r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b"


def norm(text):
    text = text.split("#")[0].strip()
    text = re.sub(r"(BYTE|WORD|DWORD|QWORD) PTR ", r"\1 ", text)
    text = re.sub(r"\[[^\]]*\]", "[m]", text)
    text = re.sub(r"\b0x[0-9a-f]+\b|\b\d+\b", "N", text)
    text = re.sub(r"\s+", " ", text)
    return text


def disasm(blob: bytes):
    with tempfile.NamedTemporaryFile(delete=False, suffix=".bin") as t:
        t.write(blob)
    out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "i386", "-M", "intel", t.name],
                         capture_output=True, text=True).stdout
    Path(t.name).unlink()
    ins = []
    for line in out.splitlines():
        m = re.match(r"\s+[0-9a-f]+:\t[0-9a-f ]+\t(.*)", line)
        if m:
            ins.append(norm(m.group(1)))
    return ins


def grams(ins, n=3):
    return Counter(tuple(ins[i:i + n]) for i in range(len(ins) - n + 1))


def jaccard(a, b):
    inter = sum((a & b).values())
    union = sum((a | b).values())
    return inter / union if union else 0.0


def main(argv):
    minscore = float(argv[argv.index("--min") + 1]) if "--min" in argv else 0.5
    import bcc
    flags = bcc.profile_flags("game")
    inv = json.loads((ROOT / "build/ke4/inventory.json").read_text())
    img = pemod.PE(ROOT / "assets/KE4CD/unpacked/com/WKE32.EXE")
    w32 = []
    for f in inv["functions"]:
        if f["kind"] != "game" or f["size"] - f["fill"] < 16:
            continue
        s = int(f["start"], 16)
        ins = disasm(img.read(s, f["size"] - f["fill"]))
        w32.append((f["start"], len(ins), grams(ins)))
    print(f"{len(w32)} WKE32 game functions disassembled", flush=True)
    rows = []
    for src in sorted((ROOT / "src").glob("*.c")):
        out, objdata = compile_w32(src, flags)
        if objdata is None:
            continue
        for m in omf.parse_object(objdata):
            for name, si, off, size in functions(m):
                if size < 24:
                    continue
                ins = disasm(bytes(m.segments[si].data[off:off + size]))
                g = grams(ins)
                if sum(g.values()) < 6:
                    continue
                scored = sorted(((jaccard(g, wg), ws, wn) for ws, wn, wg in w32), reverse=True)[:2]
                (best, at, n1), (second, at2, _) = scored[0], scored[1]
                rows.append({"unit": src.name, "v11": name.lstrip("_"), "size": size, "instructions": len(ins),
                             "w32": at, "w32_instructions": n1, "score": round(best, 3),
                             "runner_up": round(second, 3), "runner_up_at": at2})
        print(f"{src.name:12s} done", flush=True)
    rows.sort(key=lambda r: -r["score"])
    out_path = ROOT / "build/ke4/v11match.json"
    out_path.write_text(json.dumps(rows, indent=1))
    clear = [r for r in rows if r["score"] >= minscore and r["score"] - r["runner_up"] >= 0.15]
    print(f"# {len(rows)} v1.1 functions compared; {len(clear)} clear matches (score >= {minscore}, margin >= 0.15)"
          f" -> {out_path}")
    for r in clear[:40]:
        print(f"  {r['score']:.2f} (next {r['runner_up']:.2f})  {r['unit']}:{r['v11']}  ->  WKE32 {r['w32']}")


if __name__ == "__main__":
    main(sys.argv)
