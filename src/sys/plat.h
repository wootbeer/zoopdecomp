/*
 * Platform layer: the window, sound device, timer, input and the game folder.
 * plat_sdl.c is the SDL2 version for Windows, Linux and the Steam Deck.
 */
#ifndef ZOOP_PLAT_H
#define ZOOP_PLAT_H

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_W 640
#define SCREEN_H 480

/* Start up: finds the game folder (argv, ZOOP_DATA, current folder, next to
   the program or a Zoop95 folder next to it or above it), opens the window
   and the sound. Returns 0 and shows a message if the game files are missing. */
int  plat_init(int argc, char **argv);
void plat_shutdown(void);

/* The VGA screen: 640x480 bytes (5 banks of 64K for the SVGA window), and the
   DAC palette in 6-bit VGA values. */
extern uint8_t plat_vram[5 * 65536];
extern uint8_t plat_dac[768];
void plat_dac_changed(void);

/* Shows plat_vram with plat_dac, and handles window and input events.
   Called whenever the game waits; it limits itself to the display's rate. */
void plat_present(void);
void plat_pump(void);

uint64_t plat_ticks_us(void);
void plat_sleep_ms(int ms);

/* Opens a game file. DOS style names ("gfx\\zoop.out") are looked up in the
   game folder without regard to case. */
FILE *plat_fopen(const char *name, const char *mode);
const char *plat_game_dir(void);

/* Keyboard as the DOS game saw it: set 1 scan codes, pressed state and a
   queue of presses. */
extern volatile uint8_t plat_keys[128];
int  plat_key_get(void);            /* next scan code pressed, or -1 */
void plat_key_clear(void);

/* Mouse in 640x480 screen coordinates, buttons bit 0 left, bit 1 right */
void plat_mouse(int *x, int *y, int *buttons);

/* Gamepad as a joystick: x and y -1..1 scaled to -128..127, buttons bit 0 and 1 */
void plat_joystick(int *x, int *y, int *buttons, int *present);

/* The game's key bindings, for the touch controls (set 1 scan codes) */
/* On while the game asks for a name (shown at x,y,w,h on the 640x480
   screen): shows the on-screen keyboard where there is one, and turns each
   key typed into a press the game can see */
void plat_text_input(int on, int x, int y, int w, int h);

void plat_touch_bind(int up, int down, int left, int right, int fire, int pause);

int plat_quit_requested(void);

/* The program: compat.c, called from main() in plat_sdl.c */
int port_main(int argc, char *argv[]);

#ifdef __cplusplus
}
#endif
#endif
