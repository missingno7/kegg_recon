"""Run the pinned Borland C++ 5.0 compiler (toolchain.json install "bc50") deterministically.

    python ke4/tools/bcc.py [--profile NAME | FLAGS...] FILE.c [-o OUT.obj]
    from bcc import compile_c; r = compile_c(src_path, flags, out_obj)

BCC32.EXE is hash-checked against its lock before every run; it runs in a fresh scratch directory under
build/ke4/cc (no '+' in paths, which TLINK reads as a continuation), with an empty configuration file (the
install's BCC32.CFG names D:\\BC5 paths) and a clean environment. Include path: the install's INCLUDE plus ke4/src.
Profiles (compiler options) live in ke4/manifest.json "profiles".
"""
from __future__ import annotations

import hashlib
import json
import os
import shutil
import subprocess
import sys
import uuid
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
KE4 = HERE.parent
ROOT = KE4.parent
CONFIG = ROOT / "toolchain/toolchain.json"
INSTALL = "bc50"


@dataclass
class Result:
    rc: int
    out: str
    obj: Path | None
    cmd: list
    compiler_sha256: str


def install():
    cfg = json.loads(CONFIG.read_text())
    inst = cfg["installs"][INSTALL]
    root = Path(os.environ.get("KEGG_TOOLS", "C:/tools")) / inst["dir"]
    return root, inst


def checked_tool(name="bcc32"):
    root, inst = install()
    rel = inst["hosts"][name]["nt"]
    path = root / rel
    want = inst["key_files"].get(rel)
    got = hashlib.sha256(path.read_bytes()).hexdigest()
    if not want or got != want:
        raise SystemExit(f"bcc.py: {path} does not match its lock in toolchain.json ({got[:16]} vs {str(want)[:16]})")
    if "+" in str(root):
        raise SystemExit(f"bcc.py: install path {root} contains '+'")
    return path, root, got


def profile_flags(name):
    man = json.loads((KE4 / "manifest.json").read_text())
    return list(man["profiles"][name]["flags"])


def compile_c(src: Path, flags, out_obj: Path | None = None, keep=False) -> Result:
    tool, root, sha = checked_tool("bcc32")
    work = ROOT / "build/ke4/cc" / uuid.uuid4().hex[:12]
    work.mkdir(parents=True)
    try:
        (work / "empty.cfg").write_bytes(b"")
        shutil.copyfile(src, work / src.name)
        cmd = [str(tool), "+empty.cfg", "-c", *flags, f"-I{root / 'INCLUDE'};{KE4 / 'src'}", src.name]
        env = {k: os.environ[k] for k in ("SYSTEMROOT", "WINDIR", "TEMP", "TMP") if k in os.environ}
        env["PATH"] = str(root / "BIN")
        p = subprocess.run(cmd, cwd=work, env=env, capture_output=True, text=True, errors="replace")
        obj = work / (src.stem + ".obj")
        dest = None
        if p.returncode == 0 and obj.exists():
            dest = out_obj or (ROOT / "build/ke4/cc" / (src.stem + ".obj"))
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(obj, dest)
        return Result(p.returncode, p.stdout + p.stderr, dest, cmd, sha)
    finally:
        if not keep:
            shutil.rmtree(work, ignore_errors=True)


def main(argv):
    args = argv[1:]
    out = None
    if "-o" in args:
        out = Path(args[args.index("-o") + 1])
        del args[args.index("-o"):args.index("-o") + 2]
    flags = []
    if "--profile" in args:
        i = args.index("--profile")
        flags = profile_flags(args[i + 1])
        del args[i:i + 2]
    src = Path(args[-1])
    flags += args[:-1]
    r = compile_c(src, flags, out)
    print(r.out.strip())
    print(f"rc={r.rc} obj={r.obj} bcc32 sha256 {r.compiler_sha256[:16]}")
    return r.rc


if __name__ == "__main__":
    sys.exit(main(sys.argv))
