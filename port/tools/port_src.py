"""Write the port's copy of the historical sources: src/*.c and src/*.h with the PORT: edits applied.

    python port/tools/port_src.py OUT_DIR          # writes OUT_DIR/*.c, *.h (only files whose bytes change)
    python port/tools/port_src.py --check          # every edit applies exactly once; exit 1 otherwise
    python port/tools/port_src.py --sources        # the game units in link order (CMake list)

src/ stays the byte-exact historical reconstruction (Watcom rebuilds KE.EXE from it, timer.c and
picture.c even leak source bytes into the image), so the port never edits it. The few lines the
SDL3 build needs differently are listed here, each with its reason (docs/port/src-delta.md).
An edit whose `old` text is missing or ambiguous fails the build instead of being skipped.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Link order of the game units. The port's data layout (all units' .data/.bss back to back, as
# WLINK placed them) was verified with this order; it is the order of the earlier address-derived
# file names (d_025ec, t06..t19, u_00010..u_13a95). `--sources` prints it for CMake.
LINK_ORDER = [
    "colanim.c", "timer.c", "pcx.c", "picture.c", "gif.c", "joystick.c", "keyboard.c", "mouse.c",
    "fileio.c", "system.c", "game.c", "menu.c", "level.c", "lvltimer.c", "gamekey.c", "spells.c",
    "racket.c", "enemshot.c", "shots.c", "play.c", "anim.c", "tiles.c", "keyctrl.c", "tracks.c",
    "ball.c", "sprbound.c", "gradient.c", "blit.c", "smooth.c", "heights.c", "text.c", "scrdump.c",
    "sndsys.c", "snddev.c", "audio.c", "imgrot.c", "vgastate.c", "windows.c", "sbdetect.c",
    "hwdetect.c", "dpmi.c", "random.c", "heap.c", "dosmem.c", "vga.c", "scroll.c", "palette.c",
    "page.c", "main.c",
]

# (file, old text, new text). `old` must occur exactly once in the LF-normalised file.
EDITS = [
    # Host scheduling hook for the timer-installed memory poll; virtual CPU state is unchanged.
    ("timer.c",
     "#include <conio.h>\n",
     "#include <conio.h>\n"
     "extern void vhw_cpu_poll_yield(void); /* PORT: host scheduling hook; virtual CPU state is unchanged */\n"),
    ("timer.c",
     "        while (retrace_count5 == starting_tick) {\n",
     "        while (retrace_count5 == starting_tick) {\n"
     "            vhw_cpu_poll_yield(); /* PORT: virtual-machine scheduler hook for the memory poll */\n"),
    # DOS low memory (BDA, IVT) is the virtual machine's low-memory shadow.
    ("keyboard.c",
     "#define BIOS_KEYBOARD_FLAGS_ADDRESS 0x417\n",
     "#define BIOS_KEYBOARD_FLAGS_ADDRESS KE_LOWMEM(0x417) /* PORT: was 0x417 */\n"),
    ("keyboard.c",
     "#define BIOS_KEYBOARD_BUFFER_HEAD_ADDRESS 0x41a\n",
     "#define BIOS_KEYBOARD_BUFFER_HEAD_ADDRESS KE_LOWMEM(0x41a) /* PORT: was 0x41a */\n"),
    ("keyboard.c",
     "#define BIOS_KEYBOARD_BUFFER_TAIL_ADDRESS 0x41c\n",
     "#define BIOS_KEYBOARD_BUFFER_TAIL_ADDRESS KE_LOWMEM(0x41c) /* PORT: was 0x41c */\n"),
    ("dpmi.c",
     "#define EMS_INTERRUPT_VECTOR_ADDRESS 0x19c\n",
     "#define EMS_INTERRUPT_VECTOR_ADDRESS KE_LOWMEM(0x19c) /* PORT: was 0x19c */\n"),
    ("mouse.c",
     "(unsigned int *)MOUSE_INTERRUPT_VECTOR_TABLE_OFFSET;\n",
     "(unsigned int *)KE_LOWMEM(MOUSE_INTERRUPT_VECTOR_TABLE_OFFSET); /* PORT: KE_LOWMEM */\n"),
    # Watcom compares the 16-bit register with -1 as a word (cmp word,-1); gcc promotes to int.
    ("mouse.c",
     "        if (regs.w.ax == -1) {\n",
     "        if (regs.w.ax == (unsigned short)-1) { /* PORT: Watcom compares 16-bit (cmp word,-1); gcc promotes */\n"),
    # gcc rejects an old-style declaration that conflicts with a promoted definition in the same unit.
    ("heights.c",
     "extern void subdivide_heightfield();\n",
     "extern void subdivide_heightfield(short, short, short, short); /* PORT: prototype (gcc rejects old-style decl vs promoted definition) */\n"),
    ("scroll.c",
     "    extern void set_vga_horizontal_pan_register();\n",
     "    extern void set_vga_horizontal_pan_register(unsigned char); /* PORT: prototype (gcc rejects old-style decl vs promoted definition) */\n"),
    # One parameter type per unit for gcc (the port's asm translations take unsigned int).
    ("vga.c",
     "    extern void set_gc_read_map(short);\n"
     "    extern void set_seq_plane_mask(short);\n"
     "    extern void set_gc_mode(short);\n",
     "    extern void set_gc_read_map(unsigned int); /* PORT: was (short); one type per TU for gcc */\n"
     "    extern void set_seq_plane_mask(unsigned int); /* PORT: was (short); one type per TU for gcc */\n"
     "    extern void set_gc_mode(unsigned int); /* PORT: was (short); one type per TU for gcc */\n"),
]


def ported():
    """{file name: ported text} for every src file (LF line endings)."""
    out = {p.name: p.read_bytes().decode("latin-1").replace("\r\n", "\n")
           for p in sorted((ROOT / "src").glob("*.[ch]"))}
    errors = []
    for name, old, new in EDITS:
        text = out.get(name)
        n = text.count(old) if text is not None else -1
        if n != 1:
            errors.append(f"{name}: edit target {'missing file' if n < 0 else f'found {n} times'}: {old.splitlines()[0]!r}")
            continue
        out[name] = text.replace(old, new)
    if errors:
        raise SystemExit("port_src.py: src/ no longer matches the PORT edit list\n  " + "\n  ".join(errors))
    return out


def main(argv):
    if argv == ["--sources"]:
        names = sorted(p.name for p in (ROOT / "src").glob("*.c"))
        if sorted(LINK_ORDER) != names:
            raise SystemExit(f"port_src.py: LINK_ORDER does not list src/*.c: {sorted(set(LINK_ORDER) ^ set(names))}")
        print(";".join(LINK_ORDER), end="")
        return 0
    files = ported()
    if argv == ["--check"]:
        print(f"port_src.py: {len(EDITS)} edits apply to {len({e[0] for e in EDITS})} files")
        return 0
    if len(argv) != 1:
        print(__doc__)
        return 2
    out_dir = Path(argv[0])
    out_dir.mkdir(parents=True, exist_ok=True)
    for name, text in files.items():
        data = text.encode("latin-1")
        path = out_dir / name
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
