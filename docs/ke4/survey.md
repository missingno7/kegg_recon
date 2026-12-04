# Krypton Egg v4.0: first survey

Release under study: `assets/KE4/` (user supplied, ignored). Evidence levels as in AGENTS.md. Scripts:
`build/ke4survey/shared.py`, `fuzzy.py` (survey only, not tools).

## Identity (PROVEN by reading the files)

| item | value |
|---|---|
| `KE.EXE` | 499,765 bytes, SHA-256 `67df98fd474f1734a325d81f60d19c208525f571d8e859c77ebb4e02c177d9c7`, dated 1996-12-11 |
| self-description | "Version 4.0 100 levels." / "Version Commerciale 4.0 100 niveaux.", "Copyright 1995-97"; texts in English, French, German, Italian |
| data | one resource archive `ke.rsc` (18,450,663 bytes); `KE.CFG`, `KE.HS`, `SETUP.GAF`, `DDRIVERS.EXE`, FAQ in four languages |
| format | DOS/4GW LE, 2 objects (code 71 pages at 0x10000, data 21 pages at 0x60000); no 16-bit IRQ object (v1.1 has 3 objects) |
| stub | 10,832 bytes (newer DOS/4GW stub than v1.1) |

## Toolchain (STRONG)

- **Runtime library: Watcom C/C++32 10.0a, stack convention.** `tools/libscan.py` code-segment hits in the v4.0 code
  object: 10.0a `CLIB3S` 117/376 segments (27,230 bytes); 10.0 GA 111 (17,642); 10.5 88 (6,456); 10.6 85 (5,955);
  11.0 48 (3,848); 10.0a `CLIB3R` (register convention) 9 (1,881). No `MATH387*`/`MATH3*` member found.
  v1.1 is built with 10.0 GA; 10.0a is installed and pinned (`C:/tools/watcom-10.0a`, toolchain/toolchain.json).
- **Optimised code without debug frames.** Prologue fingerprint: `push ebp; mov ebp,esp` 332x in v1.1 (114,688-byte
  code object, `-d2` frames) vs 63x in v4.0 (290,816 bytes); `sub esp,imm8` 32x vs 358x. HYPOTHESIS: `-ox`/`-ot`
  family with `-s`, no `-d2`; the exact switch set must be found by compiling probes (as docs/bootstrap.md describes).

## Relation to v1.1 (PROVEN at byte level, interpretation STRONG)

- Verbatim reuse is negligible: 7 of 370 v1.1 functions (201 bytes) occur in v4.0 with fixups and rel32 calls masked;
  of v1.1's game-function bytes, 55,916 have under 10% of their 8-byte grams anywhere in v4.0. Only tiny VGA register
  helpers and the joystick calibration routines survive almost unchanged.
- The hand-written v1.1 assembly (GIF LZW decoder, span copies, sprite renderers) is not present unchanged either.
- Different codegen hides unchanged C, so this does not prove the game logic was rewritten; it proves v1.1's bytes
  and object layout cannot be reused, while v1.1's source, names and types remain the best reading aid.
- New subsystems visible in strings: VESA BIOS/driver manager (SVGA modes, "transparency map"), Gravis Ultrasound,
  CD-ROM prompt, `GAF` loader, multilingual UI, 100 levels.

## Consequences for matching and the port

- A new matching project in its own right: ~263 KB of non-library code (290,816-byte code object minus ~27 KB of
  identified library), optimised Watcom 10.0a output, a new resource format.
- The v1.1 workflow and tools carry over (oracle pinning, LE/OMF readers, check/validate/image, lockstep idea), but
  they assume one game per tree (tools/oracle.py `GAME_DIR`, manifest.json, src/).
- The SDL3 port's virtual PC would need VESA (linear or banked SVGA), possibly GUS, and CD/resource access for v4.0.
