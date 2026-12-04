/* i86.h for Borland C++ 5.0 - a scan aid only (ke4/tools/v11scan.py), never part of a reconstruction.
 * Declares the Watcom DOS/4GW interfaces the v1.1 source uses, so its portable functions compile with Borland;
 * the functions that really call them belong to v1.1's DOS platform layer and are not expected in WKE32.EXE. */
#ifndef KE4_BCSHIM_I86_H
#define KE4_BCSHIM_I86_H

struct DWORDREGS { unsigned int eax, ebx, ecx, edx, esi, edi, cflag; };
struct WORDREGS { unsigned short ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; unsigned int cflag; };
struct BYTEREGS { unsigned char al, ah, _1, _2, bl, bh, _3, _4, cl, ch, _5, _6, dl, dh, _7, _8; };
union REGS { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
struct SREGS { unsigned short es, cs, ss, ds, fs, gs; };

int int386(int, union REGS *, union REGS *);
int int386x(int, union REGS *, union REGS *, struct SREGS *);
void segread(struct SREGS *);
void _disable(void);
void _enable(void);
unsigned inp(unsigned);
unsigned inpw(unsigned);
unsigned outp(unsigned, unsigned);
unsigned outpw(unsigned, unsigned);
#define FP_SEG(p) ((unsigned)0)
#define FP_OFF(p) ((unsigned)(p))

#endif
