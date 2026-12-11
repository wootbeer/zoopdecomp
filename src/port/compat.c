/*
 * The DOS side of the port: video banks, VGA ports, the mouse driver,
 * joystick, keyboard, timers and the libraries the game linked
 * (Svga, UniVBE, the IPX network library), on top of plat.h.
 */
#include "zoop.h"
#include "plat.h"

#undef main

/* ------------------------------------------------------------------ */
/* Video: the SVGA bank window                                         */

unsigned char port_vga_window[65536];
static int cur_bank;

static void window_flush(void)
{
	memcpy(plat_vram + cur_bank * 65536, port_vga_window, 65536);
}

BOOL SvgaInit(SVGA *s)
{
	(void)s;
	cur_bank = 0;
	return TRUE;
}

void SvgaExit(SVGA *s)
{
	(void)s;
}

void SvgaGraphOn640x480x256(SVGA *s)
{
	s->bank = 0xff;
}

void SvgaGraphOff640x480x256(SVGA *s)
{
	(void)s;
}

void SvgaSetBank(SVGA *s, UBYTE bank)
{
	if (bank > 4) bank = 4;
	if (bank != cur_bank) {
		window_flush();
		cur_bank = bank;
		memcpy(port_vga_window, plat_vram + bank * 65536, 65536);
	}
	s->bank = bank;
}

void SvgaCls(SVGA *s)
{
	(void)s;
	memset(plat_vram, 0, sizeof plat_vram);
	memset(port_vga_window, 0, sizeof port_vga_window);
}

int UV_install(char *driverpath, int flag)
{
	(void)driverpath; (void)flag;
	return 1;
}

void UV_exit(void)
{
}

/* ------------------------------------------------------------------ */
/* VGA ports: the DAC and the input status register                    */

static int dac_index, dac_comp;

int port_outp(unsigned port, int value)
{
	switch (port) {
	case 0x3c8:
		dac_index = value & 0xff;
		dac_comp = 0;
		break;
	case 0x3c9:
		plat_dac[dac_index * 3 + dac_comp] = value & 0x3f;
		if (++dac_comp == 3) {
			dac_comp = 0;
			dac_index = (dac_index + 1) & 0xff;
			plat_dac_changed();
		}
		break;
	}
	return value;
}

int port_inp(unsigned port)
{
	static int status;
	if (port == 0x3da) {
		/* Retrace and blank bits flip on every read, so waits end at once */
		status ^= 0x09;
		return status;
	}
	return 0xff;
}

void PalDac(DWORD index, DWORD bgr)
{
	port_outp(0x3c8, index);
	port_outp(0x3c9, bgr & 0xff);
	port_outp(0x3c9, (bgr >> 8) & 0xff);
	port_outp(0x3c9, (bgr >> 16) & 0xff);
}

void BUFBlitTile32x32(UBYTE *src, UBYTE *dst, DWORD lines)
{
	while (lines-- > 0) {
		memcpy(dst, src, 16);
		src += 640;
		dst += 640;
	}
}

/* ------------------------------------------------------------------ */
/* Waiting                                                             */

volatile UBYTE KEY[128];

void port_idle(void)
{
	int i;
	window_flush();
	plat_touch_bind(Key_Up, Key_Down, Key_Left, Key_Right, Key_Fire, Key_Pause);
	plat_pump();
	plat_present();
	for (i = 0; i < 128; i++) KEY[i] = plat_keys[i];
	if (plat_quit_requested()) exit(0);
	plat_sleep_ms(1);
}

void port_delay(unsigned ms)
{
	uint64_t end = plat_ticks_us() + (uint64_t)ms * 1000;
	do port_idle(); while (plat_ticks_us() < end);
}

/* ------------------------------------------------------------------ */
/* Keyboard: the int 9 handler kept KEY[] by scan code                 */

void KEYSetup(void)
{
	memset((void *)KEY, 0, sizeof KEY);
	plat_key_clear();
}

void KEYReset(void)
{
}

/* ------------------------------------------------------------------ */
/* Mouse driver (int 33h)                                              */

int port_int386(int n, union REGS *in, union REGS *out)
{
	static int lastx = -1, lasty;
	int x, y, b;
	union REGS r = *in;

	if (n == 0x33) {
		plat_mouse(&x, &y, &b);
		if (lastx < 0) { lastx = x; lasty = y; }
		switch (r.w.ax) {
		case 0x00:      /* reset: present, 2 buttons */
			r.w.ax = 0xffff;
			r.w.bx = 2;
			lastx = x; lasty = y;
			break;
		case 0x03:      /* buttons and position */
			r.w.bx = (uint16_t)b;
			r.w.cx = (uint16_t)x;
			r.w.dx = (uint16_t)y;
			break;
		case 0x0b:      /* motion since the last call, in mickeys */
			r.w.cx = (uint16_t)(x - lastx);
			r.w.dx = (uint16_t)(y - lasty);
			lastx = x; lasty = y;
			break;
		}
	}
	*out = r;
	return r.x.eax;
}

int port_int386x(int n, union REGS *in, union REGS *out, struct SREGS *s)
{
	(void)s;
	*out = *in;
	(void)n;
	return out->x.eax;
}

/* ------------------------------------------------------------------ */
/* Joystick: a game controller as a centred analog stick               */

#define JOY_CENTRE 1000

void JOYTime(void)
{
}

void JOYRead(JOYSTICK *j)
{
	int x = 0, y = 0, b = 0, present = 0;
	plat_joystick(&x, &y, &b, &present);
	j->JOY1x = (UWORD)(JOY_CENTRE + x * 4);
	j->JOY1y = (UWORD)(JOY_CENTRE + y * 4);
	j->JOY2x = j->JOY2y = JOY_CENTRE;
	j->JOYd1 = (UWORD)(((b & 1) ? JOYafire : 0) | ((b & 2) ? JOYbfire : 0));
	j->JOYd2 = 0;
}

/* ------------------------------------------------------------------ */
/* Network library: no IPX network, so nobody else is ever there       */

DWORD NET_Player_Type;
BYTE  NET_Player_Name[12];
UWORD NET_Player_Level, NET_Player_Springs, NET_Player_Blocks, NET_Player_Wins;
UDWORD NET_Player_Score;
DWORD NET_Player_Count;
UBYTE NET_Player_Event;
DWORD NET_Player_Value;

void  NETSetLookWait(DWORD n) { (void)n; }
void  NETSetPulseWait(DWORD n) { (void)n; }
void  NETUserCycle(void) { }
void  NETPlayerInit(void) { }
void  NETClearNames(void) { }
DWORD NETFindGamePlayer(void) { return -1; }
DWORD NETFindAnyPlayer(void) { return -1; }
DWORD NETCheckEvent(void) { return FALSE; }
void  NETSendEvent(DWORD p, BYTE ev, DWORD val) { (void)p; (void)ev; (void)val; }
DWORD NETRandomPlayer(void) { return -1; }
void  NETSendAllPlayers(BYTE ev, DWORD val) { (void)ev; (void)val; }
void  NETSetPlayerLevelSprings(void) { }
DWORD NETIsPlayer(DWORD p) { (void)p; return FALSE; }
char *NETGetPlayerName(DWORD p) { (void)p; return NULL; }
DWORD NETGetPlayerType(DWORD p) { (void)p; return 0; }
DWORD NETGetPlayerWins(DWORD p) { (void)p; return 0; }
DWORD NETGetPlayerScore(DWORD p) { (void)p; return 0; }
DWORD NETFindPlayerFrom(void) { return -1; }
DWORD NETNotFull(void) { return TRUE; }
DWORD NETFindIdlePlayer(void) { return -1; }
DWORD NETMaxPlayerCount(void) { return 4; }

/* ------------------------------------------------------------------ */
/* Out of range GLine[] entries, at their DOS addresses                */

#define DOS_GLINE       0x490a4
#define DOS_GFXCAS_PAL  (0x48d9c + 8)       /* GFXCas.palette */
#define DOS_DANGERLINE  0x49144
#define DOS_BUF1        0x59a58
#define DOS_BUF2        0xa4a58
#define DOS_BUF3        0xefa58

LINE *port_gline(int n)
{
	static LINE elsewhere;
	uint32_t a;
	if (n >= 0 && n < NUMLINES) return &GLine[n];
	a = DOS_GLINE + (uint32_t)n * sizeof(LINE);
	if (a >= DOS_GFXCAS_PAL && a + sizeof(LINE) <= DOS_GFXCAS_PAL + 768)
		return (LINE *)(GFXCas.palette + (a - DOS_GFXCAS_PAL));
	if (a >= DOS_DANGERLINE && a + sizeof(LINE) <= DOS_DANGERLINE + NUMLINES)
		return (LINE *)((UBYTE *)DangerLine + (a - DOS_DANGERLINE));
	if (a >= DOS_BUF1 && a + sizeof(LINE) <= DOS_BUF1 + 307200)
		return (LINE *)(buf1 + (a - DOS_BUF1));
	if (a >= DOS_BUF2 && a + sizeof(LINE) <= DOS_BUF2 + 307200)
		return (LINE *)(buf2 + (a - DOS_BUF2));
	if (a >= DOS_BUF3 && a + sizeof(LINE) <= DOS_BUF3 + 307200)
		return (LINE *)(buf3 + (a - DOS_BUF3));
	return &elsewhere;
}

/* ------------------------------------------------------------------ */
/* C library                                                           */

static char *to_base(unsigned long v, int neg, char *buf, int radix)
{
	char tmp[40];
	int n = 0, i = 0;
	if (radix < 2 || radix > 36) radix = 10;
	do {
		int d = (int)(v % radix);
		tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
		v /= radix;
	} while (v);
	if (neg) buf[i++] = '-';
	while (n) buf[i++] = tmp[--n];
	buf[i] = 0;
	return buf;
}

char *port_itoa(int value, char *buf, int radix)
{
	if (radix == 10 && value < 0) return to_base(0ul - (unsigned long)(unsigned)value, 1, buf, radix);
	return to_base((unsigned)value, 0, buf, radix);
}

char *port_ltoa(long value, char *buf, int radix)
{
	if (radix == 10 && value < 0) return to_base(0ul - (unsigned long)value, 1, buf, radix);
	return to_base((unsigned long)value, 0, buf, radix);
}

FILE *port_fopen(const char *name, const char *mode)
{
	return plat_fopen(name, mode);
}

/* ------------------------------------------------------------------ */

void zoop_main(int argc, char *argv[]);

static void shutdown_at_exit(void)
{
	plat_shutdown();
}

/* plat_sdl.c's main() calls this, so SDL can wrap main where it needs to */
int port_main(int argc, char *argv[])
{
	setvbuf(stdout, NULL, _IONBF, 0);
	if (!plat_init(argc, argv)) return 1;
	atexit(shutdown_at_exit);
	zoop_main(argc, argv);
	return 0;
}
