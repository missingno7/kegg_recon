# Krypton Egg v4.0: first survey

Release under study: `assets/KE4/` (user supplied, ignored). Evidence levels as in AGENTS.md. Scripts:
`ke4/tools/shared.py`, `fuzzy.py` (survey scripts; output under build/).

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

## The v4.0 CD (PROVEN by reading the files; unpacked with ke4/tools/extract.py, gzip only, nothing executed)

The CD (autorun "Krypton Egg", also Iko San and Dynamite Joe) holds two editions, `krypton/com/cdrom` (commercial)
and `krypton/share/cdrom` (shareware), each with its own `ke.rsc` (commercial 18,450,663 bytes, shareware 18,470,287) and gzip'd programs.
Copied to `assets/KE4CD/` (ignored): `cd/` is a byte-exact copy of the Krypton Egg files and the CD-root installer,
`unpacked/{com,share}/` holds every program gunzipped to its stored name, `SHA256SUMS` covers both
(ke4/tools/copycd.py). The pristine commercial DOS original is `assets/KE4CD/unpacked/com/KE.EXE`:

| file | commercial | shareware | build |
|---|---|---|---|
| `KE.EXE` (DOS, LE) | 499,765 bytes, SHA-256 `358fa25c3eec28b0...` | 449,473 bytes | Watcom C/C++32 (above) |
| `WKE.EXE` (Win16, NE) | 467,568 bytes | 439,400 bytes | Watcom C/C++16 runtime |
| `WKE32.EXE` (Win32, PE) | 420,352 bytes | 382,464 bytes | Borland C++ ("Borland C++ - Copyright 1995 Borland Intl.", linker 2.25, CODE/DATA sections); imports KERNEL32, USER32, GDI32, WINMM, WING32 |

- **`assets/KE4/KE.EXE` is not the original.** It differs from the CD's commercial `KE.EXE` in exactly 12 bytes: six
  `jnz rel32` (`0f 85`) turned into `nop; jmp rel32` (`90 e9`) at file offsets 0x382a7, 0x387ac, 0x3e711, 0x4e346,
  0x4fe63, 0x5312d (STRONG: a crack of the CD check). A matching reconstruction must target the CD original.
- Three compilers built one game: the same source compiled for DOS/4GW, Win16 and Win32 gives three independent
  views of each function (useful to recover source); the Win32 build talks to Windows only through WinG/GDI/WinMM.
- Borland C++ 4.5x/5.0 (the Win32 toolchain) is not installed under C:/tools.

## Win32 toolchain: Borland C++ 4.52 tested (2026-12-04)

Installed from the user's CD image (`C:/tools/download/Borland C++ 4.52/BCPP4_52.ISO`, the uncompressed `BC45` tree
extracted to `C:/tools/bc-4.52`; a `+` in the path breaks TLINK response files). `BCC32.EXE`: "Borland C++ 4.52
for Win32"; `TLINK32.EXE`: "Turbo Link Version 1.50 for Win32". tools/omf.py now reads Borland virtual segments
(VIRDEF) and ke4/tools/pescan.py scans PE sections.

- **Not the exact toolchain (PROVEN for the startup module).** `WKE32.EXE`'s entry code matches 4.52's
  `C0W32.OBJ` (`c0ntw.ASM`) except one extra instruction, `mov [data],edx` (`89 15 ...`) after `mov edx,fs:[4]`.
  Only 44/1304 `CW32.LIB` code segments (1,542 bytes) occur in the code section (`CW32MT.LIB` 43).
- The PE linker version field (2.25) is also what TLINK32 1.50 writes, so it does not separate versions.
- Turbo C++ 4.5 for Windows (also supplied) has no 32-bit compiler.

Borland C++ 5.02 (user's CD image `BCPP502.ISO`, `BC5` tree extracted to `C:/tools/bc-5.02`; "Borland C++ 5.2 for
Win32 ... 1997", "Turbo Link Version 2.0.68.0"):
- Startup further away: 5.02's `C0W32.OBJ` drops the `fs:[4]` stack-limit code that the game shares with 4.52.
- Runtime closer: 105/1853 `CW32.LIB` code segments (11,214 bytes) occur in the game, vs 44 (1,542) for 4.52.
- **Conclusion (STRONG): the game was built with a release between 4.52 (Aug 1995) and 5.02 (1997), i.e. Borland
  C++ 5.0 or 5.01 (1996)**: its startup is 4.52's plus one store, its runtime is closer to 5.x.

**Borland C++ 5.0 identified (STRONG).** Installed from the user's archive repository
(`C:/tools/download/borland-cpp-ide`, one release per commit; exported with `git archive`, the repository left
untouched): 5.0 = commit `68856aab` ("BCD50R1 from own CD dump") -> `C:/tools/bc-5.0` ("Borland C++ 5.0 for Win32
Copyright (c) 1993, 1996"); 4.5 = `897e9590` -> `C:/tools/bc-4.5`.

| version | `C0W32.OBJ` startup in `WKE32.EXE` | `CW32.LIB` code segments found |
|---|---|---|
| 4.5 | no (lacks the `mov [data],edx` store) | 44 / 1,303 (1,542 bytes) |
| 4.52 | no (same) | 44 / 1,304 (1,542 bytes) |
| **5.0** | **yes, 121 bytes, fixups masked** | **115 / 1,470 (21,169 bytes)** |
| 5.02 | no (restructured) | 105 / 1,853 (11,214 bytes) |

5.01 (a 5.0 maintenance release) is not available to test and could share 5.0's startup; compiling probe functions
with 5.0 and comparing game code will decide whether 5.0 itself reproduces the game.

## Cross-build evidence (ke4/tools/crossref.py, 2026-12-05)

| strings (>= 6 chars) | v1.1 DOS | v4 DOS | v4 Win32 | v4 Win16 |
|---|---|---|---|---|
| total | 371 | 2,042 | 2,776 | 1,896 |
| shared with v4 Win32 | 69 | 1,792 | - | 1,813 |

- **v4.0 DOS, Win16 and Win32 are builds of one source base (STRONG):** 1,792 of the DOS build's 2,042 strings
  (88%) occur in the Win32 build, including all four languages' game texts and the engine's diagnostics. Credits:
  "PROGRAMMING: MARC BASSINI 1995 WINDOWS / XAVIER KRAL 1995 DOS" (Windows port by Marc Bassini).
- **v1.1 -> v4.0 is a rewrite on a new engine (STRONG):** 69 shared strings with Win32 (help texts, credits); 195 of
  1,975 sampled v1.1 data windows reappear in v4 DOS, 22 in Win32; 7/370 functions at byte level (above).
- **No debug information** in any build (no Borland TD32 / Watcom / CodeView signature).
- **Original names leak through diagnostics** (PROVEN as strings): the v4 engine ("TOOLKIT") uses `MODULE_Verb`
  names - `ANM_Play`, `BMP_Remove_Virtual_Screen`, `BMP_Reserve`, `BMP_Rotate`, `CMAP_Cycle`, `CMAP_Mix_Effect`,
  `CMAP_Spread`, `DIR_Make`, `GOB_Rotate`, `MEM_Free`, `TMR_Function_Add`, `Scroll_Reserve`, `Scroll_Free`,
  `Setup_Read`, `Screen_Get_Address`, `Rectangle_Backup`, `Line_Draw_Half`, `Gradient_Fill`, `Loop_Per_MS`,
  `MS_Per_Frame` (20 in WKE32.EXE). v1.1 leaks `Init_keyb_manager`, `Init_vbl_manager`, `X_mem`, `B_mem`.
- **Two oracles for one source:** the shared (non-platform) C should rebuild both the DOS build (Watcom 10.0a,
  installed and pinned) and the Win32 build (Borland C++ 5.0); a function that matches under both compilers is
  doubly constrained.

## Two oracles in practice (2026-12-05)

Win32 `WKE32.EXE` is the target; shared code is also checked against the DOS build (`ke4/tools/dos.py`: Watcom
10.0a via tools/dosrun.py, the candidate is searched in the DOS code object since addresses differ; a hit needs equal
bytes outside fixups, absolute fixups exactly on LE fixups, no LE fixup under a call, and consistent targets per name).
- The register-variable loop probe (Win32 `0xf430`) is FOUND once in the DOS build (code offset `0x32311`) with
  Watcom `-3s -s` (also `-ox`, `-oil`, `-ol`, `-oe`; not `-ot`, `-oneatx`, `-otexan`, `-os`): one C source, two
  compilers, both exact. Profile `dos` = `-3s -s` (HYPOTHESIS).
- Three probes are not found under any tested option set; the DOS code passes some arguments in registers
  (`mov ebp,[...]; call`) and others on the stack, so per-function calling conventions (`#pragma aux`) or
  build-specific source must be examined per counterpart.
- `ke4/tools/pairs.py` pairs functions through strings referenced from code in both builds: 817 strings are unique
  in both, 82 referenced directly from Win32 code; 55 Win32 functions get a consistent DOS counterpart region. Most
  game text is reached through pointer tables (to follow next), and callees of paired functions can be paired by
  call order.

## Bootstrap from v1.1 (2026-12-05): the code was rewritten

The v1.1 reconstruction (src/*.c, readable and exact for v1.1) was recompiled with each v4.0 toolchain and searched:
- `ke4/tools/v11scan.py dos` (Watcom 10.0a, strict search in the v4.0 DOS build): 3 of 312 v1.1 functions occur
  unchanged with `-3s -s` (`install_keyboard_input_handler`, `seed_random_generator`, `initialize_vga_map_mask`,
  together 92 bytes), 5 ambiguous; `-ox` variants 2, `-ot` 0.
- `ke4/tools/v11scan.py w32` (Borland 5.0 `-O2`, a Watcom-header shim `ke4/tools/bcshim/i86.h` for compiling only):
  1 of 199 (`seed_random_generator`); 12 units do not compile (Watcom-specific code: interrupts, `__far`).
- `ke4/tools/v11match.py` (similarity of normalised instruction 3-grams, v1.1 compiled by Borland vs every WKE32
  game function): of 185 functions only `read_sprite_frame_bounds` matches clearly (1.00, WKE32 `0x3a294`); the
  second "match" lands in Borland's runtime (`srand`-like); 174 score <= 0.3.
- **Conclusion (STRONG): v4.0's code is a rewrite.** v1.1 contributes knowledge (game rules, data formats, asset
  names, its leaked names), not source to reuse; the v4.0 sources must be reconstructed on their own, with the
  DOS build as the second oracle.

## Link order and unit boundaries (2026-12-05)

String literals referenced from WKE32 game code rise monotonically with code address (2 descents in 279
consecutive references; `ke4/tools/modules.py` and its analysis): code and initialized DATA of every object file
are in one shared link order, so each source file is a contiguous code stretch with a contiguous data stretch.
Exact boundaries still need a second signal (inter-object alignment padding, the leaked `MODULE_Verb` names, DOS
counterparts); the first block-splitting heuristic of modules.py is too strict (shared globals) and is to be
replaced.
