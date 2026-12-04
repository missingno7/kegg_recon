# Krypton Egg 4.0 for Win32: matching reconstruction

Goal: C source that the original toolchain, **Borland C++ 5.0 for Win32**, rebuilds into the original
`WKE32.EXE` byte for byte (the commercial edition from the v4.0 CD; the Windows builds call themselves "Version 1.0,
100 levels"). Same rules as the v1.1 reconstruction at the repository root (AGENTS.md): the original is immutable
and pinned, the verifier decides, no byte-emitting tricks, PROVEN / STRONG / HYPOTHESIS kept apart.
Background and evidence: docs/ke4/survey.md.

## Layout

| path | content |
|---|---|
| `manifest.json` | status file: pinned original (`assets/KE4CD/unpacked/com/WKE32.EXE`, SHA-256), toolchain, compiler profiles, code layout, probes, verified functions/units |
| `src/` | reconstructed C (verified material only) |
| `probes/` | single-function experiments that settle compiler options; each is EXACT under `profiles.game` |
| `tools/` | `pe.py` (PE reader), `inventory.py` (function starts, runtime vs game code), `bcc.py` (pinned compiler runner), `check.py` (per-function verifier), `pescan.py` (Borland runtime library scan), survey and CD scripts |
| `wing32/` | replacement `WING32.DLL` that runs the original game on modern Windows (see its README) |

## Toolchain

`toolchain/toolchain.json` install `bc50` (`C:/tools/bc-5.0`, from a pinned git commit of the user's archive
repository; `python toolchain/install.py --install bc50` recreates and verifies it). `ke4/tools/bcc.py` hash-checks
`BCC32.EXE` before every run, compiles in a fresh scratch directory under `build/ke4/cc` with an empty
configuration file and a clean environment.

## Verifying a function

```
python ke4/tools/ke4check.py CAND.c FUNC RVA --profile game
```

EXACT requires every byte outside fixup fields to match, every absolute fixup to sit on a relocation of the original
(and no other relocation inside the function), and every fixup to point where the original points: external names
are resolved through `manifest.json` `symbols` (name -> RVA) or a placeholder suffix `_<hex>` (a VA if >= 0x400000,
else an RVA), e.g. `table_45399c`, `func_17f10`. Unresolvable targets give UNRESOLVED, never EXACT. The probes'
mutations (a changed constant, index, call target, or swapped data reference) are all rejected.

## Status (2026-12-05)

- Code layout: startup `0x1000`, game code `0x1079-0x42b9c` (about 270 KB), Borland runtime `0x42b9c-0x4aa00`
  (`python ke4/tools/inventory.py`: 1,356 function starts).
- Compiler profile `game` = `-O2` (HYPOTHESIS): 5 game functions EXACT; frameless functions need `-k-` or
  optimisation, the register-variable loop needs optimisation with register variables; `-O1`/`-O2`/`-Ox` not yet
  separated.
- Second oracle: the v4.0 DOS build (`ke4/tools/dos.py`, Watcom 10.0a, profile `dos` = `-3s -s` HYPOTHESIS); probe
  `0xf430` exact under both compilers. `ke4/tools/pairs.py`: 55 Win32 functions paired with DOS counterparts.
- v1.1 bootstrap done: v4.0's code is a rewrite (3 tiny v1.1 functions occur unchanged in DOS v4.0, 1 in Win32,
  1 clear similarity match); see docs/ke4/survey.md.
- Link order: string literals rise with code address, so each source file is one code stretch + one data stretch;
  unit boundaries still to be cut. Next: DOS function inventory and call-graph pairing, unit segmentation, then
  lifting (engine modules first: their names leak through diagnostics).
