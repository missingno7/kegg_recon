# WING32.DLL stand-in: run Krypton Egg 4.0 for Win32 (`WKE32.EXE`) on modern Windows

The original Win32 build (Borland C++, 1996) draws through Microsoft WinG 1.0 and was made for Windows 95.
On NT-based Windows (2000 ... 11) it fails twice: WinG's own `WING32.DLL` refuses to run outside the system
directory, and the game executes Windows 95-only instructions (`cli`/`sti` and reads of the VGA retrace port
3DAh while it calibrates its timing), which raise `STATUS_PRIVILEGED_INSTRUCTION`.

This replacement `WING32.DLL`, placed next to `WKE32.EXE`, fixes both without changing the game:
- `wing32.c`: the six WinG calls the game imports (`WinGCreateDC`, `WinGRecommendDIBFormat`, `WinGCreateBitmap`,
  `WinGSetDIBColorTable`, `WinGBitBlt`, `WinGStretchBlt`) on GDI DIB sections; Windows converts the 8-bit
  frames to the desktop's colour depth itself.
- `portemu.c`: a vectored exception handler that emulates `cli`/`sti` (no-ops) and `in`/`out` (port 3DAh returns
  a 70 Hz retrace bit from the performance counter); every port the game touches is logged once to
  `wing32.log` next to the game (only 3DAh so far).

Build (MSYS2 MinGW32, the same toolchain as the SDL3 port):

```
gcc -O2 -Wall -shared -o WING32.DLL wing32.c portemu.c wing32.def -lgdi32 -Wl,--kill-at,--enable-stdcall-fixup -static-libgcc
```

Run: a folder with `WKE32.EXE` (`assets/KE4CD/unpacked/com/`), this `WING32.DLL`, `ke.rsc`, `SETUP.GAF` and a
setup file `WKE32.CFG` (the format of the DOS `KE.CFG` written by the installer: `ProductName = wke`,
`InstallSourcePath = <CD>\KRYPTON\COM\CDROM\`, language, controls). Verified 2026-12-04 on Windows 11: the game
starts and renders a level with correct colours. Not yet checked: sound, input, full play, the 640x400 image is
drawn unscaled in the top-left of a 960x600 window.
