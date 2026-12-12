/*
 * DOS and Watcom services the decompiled game uses, for the port.
 * zoop.h includes this instead of <i86.h> and <conio.h> when the compiler
 * is not Watcom. compat.c implements it on top of plat.h.
 */
#ifndef ZOOP_COMPAT_H
#define ZOOP_COMPAT_H

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- i86.h: real mode interrupts (only the mouse is emulated) ---- */
struct DWORDREGS { uint32_t eax, ebx, ecx, edx, esi, edi, cflag; };
struct WORDREGS  { uint16_t ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; uint32_t cflag; };
struct BYTEREGS  { uint8_t al, ah, _1[2], bl, bh, _2[2], cl, ch, _3[2], dl, dh, _4[2]; };
union REGS { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
struct SREGS { uint16_t es, cs, ss, ds, fs, gs; };

#define int386  port_int386
#define int386x port_int386x
int port_int386(int n, union REGS *in, union REGS *out);
int port_int386x(int n, union REGS *in, union REGS *out, struct SREGS *s);
#define FP_SEG(p) 0
#define FP_OFF(p) 0

/* ---- conio.h: VGA ports ---- */
#define inp  port_inp
#define outp port_outp
int port_inp(unsigned port);
int port_outp(unsigned port, int value);

/* ---- Watcom C library extras ---- */
#define delay port_delay
#define itoa  port_itoa
#define ltoa  port_ltoa
void  port_delay(unsigned ms);
char *port_itoa(int value, char *buf, int radix);
char *port_ltoa(long value, char *buf, int radix);

/* Game files: DOS names in the game folder, writes to the save folder */
#define fopen port_fopen
FILE *port_fopen(const char *name, const char *mode);

/* The game's main() becomes zoop_main(); compat.c has the real main */
#define main zoop_main

/* Called inside the game's busy-wait loops: shows the screen, reads input
   and sleeps a little. Exits the program when the window is closed. */
void port_idle(void);
#define PORT_IDLE() port_idle()

/* Name entry starts and ends: shows and hides the on-screen keyboard on
   phones, and makes sure each key typed there is seen by the game. */
#define PORT_TEXTINPUT(on, x, y, w, h) plat_text_input(on, x, y, w, h)
void plat_text_input(int on, int x, int y, int w, int h);

/* The 64K VGA window at 0xa0000. SvgaSetBank swaps the bank in and out of
   it, so pointers the game keeps into the window stay valid. */
extern unsigned char port_vga_window[65536];
#define VGA_WINDOW port_vga_window
#define BANK_COPY(i) ((i) == 4 ? 307200 - 4 * 65536 : 65536)

/* GLine[n] for a sprite's line - 1, which is out of range for sprites on
   no line. Gives the memory the DOS game reached there, so the original
   behaviour (reads of the palette, writes into buf2) is kept. */
struct LINE;
struct LINE *port_gline(int n);
#define GLINE(n) (*port_gline(n))

#ifdef __cplusplus
}
#endif
#endif
