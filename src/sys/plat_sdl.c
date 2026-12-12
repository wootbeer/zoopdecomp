/*
 * SDL2 platform layer. See plat.h.
 */
#include "plat.h"
#include "ail.h"
#include <SDL.h>
#ifdef __ANDROID__
#include <jni.h>
#endif
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

uint8_t plat_vram[5 * 65536];
uint8_t plat_dac[768];
volatile uint8_t plat_keys[128];

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_AudioDeviceID audio;
static SDL_Thread *timer_thread;
static volatile int timer_run;
static SDL_GameController *pad;
static uint32_t rgb[256];
static int rgb_dirty = 1;
static int quit;
static char game_dir[1024];
static uint64_t last_present;

static uint8_t keyq[64];
static int keyq_head, keyq_tail;

/* ------------------------------------------------------------------ */
/* Game folder and files                                               */

static int is_dir(const char *p)
{
#ifdef _WIN32
	DWORD a = GetFileAttributesA(p);
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
	struct stat st;
	return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

/* Finds `name` in folder `dir` ignoring case; writes the real path to out. */
static int find_ci(const char *dir, const char *name, char *out, size_t outsz)
{
#ifdef _WIN32
	snprintf(out, outsz, "%s\\%s", dir, name);
	return GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES;
#else
	DIR *d;
	struct dirent *e;
	snprintf(out, outsz, "%s/%s", dir, name);
	if (access(out, F_OK) == 0) return 1;
	d = opendir(dir);
	if (!d) return 0;
	while ((e = readdir(d)) != NULL) {
		if (!strcasecmp(e->d_name, name)) {
			snprintf(out, outsz, "%s/%s", dir, e->d_name);
			closedir(d);
			return 1;
		}
	}
	closedir(d);
	return 0;
#endif
}

/* "gfx\\zoop.out" -> real path under the game folder. Returns 0 if missing,
   with out set to where a new file would go. */
static int game_path(const char *name, char *out, size_t outsz)
{
	char dir[1024], part[256];
	const char *p = name;
	snprintf(dir, sizeof dir, "%s", game_dir);
	for (;;) {
		size_t n = strcspn(p, "\\/");
		if (n >= sizeof part) n = sizeof part - 1;
		memcpy(part, p, n);
		part[n] = 0;
		if (p[n] == 0) {
			if (find_ci(dir, part, out, outsz)) return 1;
			snprintf(out, outsz, "%s/%s", dir, part);
			return 0;
		}
		if (!find_ci(dir, part, out, outsz)) {
			snprintf(out, outsz, "%s/%s", dir, part);
			return 0;
		}
		snprintf(dir, sizeof dir, "%s", out);
		p += n + 1;
	}
}

/* Files the game writes (ZOOP.SET, HISCCON.DAT, HISCLEV.DAT) go to the
   user's save folder, since the game folder may be read only. Reads look
   there first. Everything is opened in binary mode. */
static char save_dir[1024];

static const char *save_path(const char *name, char *out, size_t outsz)
{
	const char *base = name + strlen(name);
	while (base > name && base[-1] != '\\' && base[-1] != '/') base--;
	snprintf(out, outsz, "%s%s", save_dir, base);
	return out;
}

FILE *plat_fopen(const char *name, const char *mode)
{
	char path[1024], m[8];
	FILE *f;
	snprintf(m, sizeof m, "%s%s", mode, strchr(mode, 'b') ? "" : "b");
	if (save_dir[0]) {
		if (mode[0] != 'r') return fopen(save_path(name, path, sizeof path), m);
		f = fopen(save_path(name, path, sizeof path), m);
		if (f) return f;
	}
	if (!game_path(name, path, sizeof path) && mode[0] == 'r') return NULL;
	return fopen(path, m);
}

const char *plat_game_dir(void)
{
	return game_dir;
}

void *plat_load_file(const char *name, long *size)
{
	FILE *f = plat_fopen(name, "rb");
	void *buf;
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	*size = ftell(f);
	fseek(f, 0, SEEK_SET);
	buf = malloc(*size > 0 ? *size : 1);
	if (buf && fread(buf, 1, *size, f) != (size_t)*size) { free(buf); buf = NULL; }
	fclose(f);
	return buf;
}

static int has_game(const char *dir)
{
	char gfx[1024], out[1024];
	return is_dir(dir) && find_ci(dir, "GFX", gfx, sizeof gfx) && find_ci(gfx, "ZOOP.OUT", out, sizeof out);
}

static int pick_game_dir(int argc, char **argv)
{
	const char *env = getenv("ZOOP_DATA");
	char *base = SDL_GetBasePath();
	char cand[1024];
	int i, ok = 0;
	if (argc > 1 && argv[1][0] != '-' && has_game(argv[1])) {
		snprintf(game_dir, sizeof game_dir, "%s", argv[1]);
		ok = 1;
	} else if (env && has_game(env)) {
		snprintf(game_dir, sizeof game_dir, "%s", env);
		ok = 1;
	} else if (has_game(".")) {
		snprintf(game_dir, sizeof game_dir, ".");
		ok = 1;
#ifdef __ANDROID__
	} else if (SDL_AndroidGetExternalStoragePath()) {
		/* Android/data/<package>/files on the phone's storage, or a Zoop95 folder in it */
		const char *ext = SDL_AndroidGetExternalStoragePath();
		snprintf(cand, sizeof cand, "%s/Zoop95", ext);
		if (has_game(ext)) { snprintf(game_dir, sizeof game_dir, "%s", ext); ok = 1; }
		else if (has_game(cand)) { snprintf(game_dir, sizeof game_dir, "%s", cand); ok = 1; }
#endif
	} else if (base) {
		const char *tries[] = { "%s", "%sZoop95", "%s../Zoop95", "%sZoop", "%s../Zoop" };
		for (i = 0; i < 5 && !ok; i++) {
			snprintf(cand, sizeof cand, tries[i], base);
			if (has_game(cand)) { snprintf(game_dir, sizeof game_dir, "%s", cand); ok = 1; }
		}
	}
	SDL_free(base);
	return ok;
}

/* ------------------------------------------------------------------ */
/* Sound and timer                                                     */

static void SDLCALL audio_cb(void *user, Uint8 *stream, int len)
{
	(void)user;
	AIL_port_render((int16_t *)stream, len / 4);
}

void plat_audio_lock(void)
{
	if (audio) SDL_LockAudioDevice(audio);
}

void plat_audio_unlock(void)
{
	if (audio) SDL_UnlockAudioDevice(audio);
}

uint64_t plat_ticks_us(void)
{
	static uint64_t freq;
	if (!freq) freq = SDL_GetPerformanceFrequency();
	return (uint64_t)((double)SDL_GetPerformanceCounter() * 1000000.0 / (double)freq);
}

void plat_sleep_ms(int ms)
{
	SDL_Delay(ms);
}

/* Paused (Android: the touch controls' settings are open): the game, its
   timer and the sound stop where they are. pause_us: the time spent paused,
   kept out of the timer's clock so it doesn't catch up afterwards. */
static volatile int paused;
static volatile uint64_t pause_us;

/* The game's timer interrupt: AIL timers (the game's 60 Hz tick) run here */
static int SDLCALL timer_main(void *arg)
{
	(void)arg;
	while (timer_run) {
		if (!paused) AIL_port_service_timers(plat_ticks_us() - pause_us);
		SDL_Delay(1);
	}
	return 0;
}

/* ------------------------------------------------------------------ */
/* Input                                                               */

/* SDL scancode -> DOS set 1 scan code (0x80 bit: the extended keys keep
   their base code, which is what a DOS keyboard handler saw after E0) */
static int dos_scancode(SDL_Scancode s)
{
	switch (s) {
	case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_AC_BACK: return 0x01;
	case SDL_SCANCODE_1: return 0x02; case SDL_SCANCODE_2: return 0x03;
	case SDL_SCANCODE_3: return 0x04; case SDL_SCANCODE_4: return 0x05;
	case SDL_SCANCODE_5: return 0x06; case SDL_SCANCODE_6: return 0x07;
	case SDL_SCANCODE_7: return 0x08; case SDL_SCANCODE_8: return 0x09;
	case SDL_SCANCODE_9: return 0x0a; case SDL_SCANCODE_0: return 0x0b;
	case SDL_SCANCODE_MINUS: return 0x0c; case SDL_SCANCODE_EQUALS: return 0x0d;
	case SDL_SCANCODE_BACKSPACE: return 0x0e; case SDL_SCANCODE_TAB: return 0x0f;
	case SDL_SCANCODE_Q: return 0x10; case SDL_SCANCODE_W: return 0x11;
	case SDL_SCANCODE_E: return 0x12; case SDL_SCANCODE_R: return 0x13;
	case SDL_SCANCODE_T: return 0x14; case SDL_SCANCODE_Y: return 0x15;
	case SDL_SCANCODE_U: return 0x16; case SDL_SCANCODE_I: return 0x17;
	case SDL_SCANCODE_O: return 0x18; case SDL_SCANCODE_P: return 0x19;
	case SDL_SCANCODE_LEFTBRACKET: return 0x1a; case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
	case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x1c;
	case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return 0x1d;
	case SDL_SCANCODE_A: return 0x1e; case SDL_SCANCODE_S: return 0x1f;
	case SDL_SCANCODE_D: return 0x20; case SDL_SCANCODE_F: return 0x21;
	case SDL_SCANCODE_G: return 0x22; case SDL_SCANCODE_H: return 0x23;
	case SDL_SCANCODE_J: return 0x24; case SDL_SCANCODE_K: return 0x25;
	case SDL_SCANCODE_L: return 0x26; case SDL_SCANCODE_SEMICOLON: return 0x27;
	case SDL_SCANCODE_APOSTROPHE: return 0x28; case SDL_SCANCODE_GRAVE: return 0x29;
	case SDL_SCANCODE_LSHIFT: return 0x2a; case SDL_SCANCODE_BACKSLASH: return 0x2b;
	case SDL_SCANCODE_Z: return 0x2c; case SDL_SCANCODE_X: return 0x2d;
	case SDL_SCANCODE_C: return 0x2e; case SDL_SCANCODE_V: return 0x2f;
	case SDL_SCANCODE_B: return 0x30; case SDL_SCANCODE_N: return 0x31;
	case SDL_SCANCODE_M: return 0x32; case SDL_SCANCODE_COMMA: return 0x33;
	case SDL_SCANCODE_PERIOD: return 0x34; case SDL_SCANCODE_SLASH: case SDL_SCANCODE_KP_DIVIDE: return 0x35;
	case SDL_SCANCODE_RSHIFT: return 0x36; case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
	case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return 0x38;
	case SDL_SCANCODE_SPACE: return 0x39; case SDL_SCANCODE_CAPSLOCK: return 0x3a;
	case SDL_SCANCODE_F1: return 0x3b; case SDL_SCANCODE_F2: return 0x3c;
	case SDL_SCANCODE_F3: return 0x3d; case SDL_SCANCODE_F4: return 0x3e;
	case SDL_SCANCODE_F5: return 0x3f; case SDL_SCANCODE_F6: return 0x40;
	case SDL_SCANCODE_F7: return 0x41; case SDL_SCANCODE_F8: return 0x42;
	case SDL_SCANCODE_F9: return 0x43; case SDL_SCANCODE_F10: return 0x44;
	case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45; case SDL_SCANCODE_SCROLLLOCK: return 0x46;
	case SDL_SCANCODE_KP_7: case SDL_SCANCODE_HOME: return 0x47;
	case SDL_SCANCODE_KP_8: case SDL_SCANCODE_UP: return 0x48;
	case SDL_SCANCODE_KP_9: case SDL_SCANCODE_PAGEUP: return 0x49;
	case SDL_SCANCODE_KP_MINUS: return 0x4a;
	case SDL_SCANCODE_KP_4: case SDL_SCANCODE_LEFT: return 0x4b;
	case SDL_SCANCODE_KP_5: return 0x4c;
	case SDL_SCANCODE_KP_6: case SDL_SCANCODE_RIGHT: return 0x4d;
	case SDL_SCANCODE_KP_PLUS: return 0x4e;
	case SDL_SCANCODE_KP_1: case SDL_SCANCODE_END: return 0x4f;
	case SDL_SCANCODE_KP_2: case SDL_SCANCODE_DOWN: return 0x50;
	case SDL_SCANCODE_KP_3: case SDL_SCANCODE_PAGEDOWN: return 0x51;
	case SDL_SCANCODE_KP_0: case SDL_SCANCODE_INSERT: return 0x52;
	case SDL_SCANCODE_KP_PERIOD: case SDL_SCANCODE_DELETE: return 0x53;
	case SDL_SCANCODE_F11: return 0x57; case SDL_SCANCODE_F12: return 0x58;
	default: return 0;
	}
}

int plat_key_get(void)
{
	int k;
	if (keyq_head == keyq_tail) return -1;
	k = keyq[keyq_tail];
	keyq_tail = (keyq_tail + 1) % 64;
	return k;
}

void plat_key_clear(void)
{
	keyq_head = keyq_tail = 0;
}

static void key_set(int code, int down)
{
	plat_keys[code] = (uint8_t)down;
	if (down && (keyq_head + 1) % 64 != keyq_tail) {
		keyq[keyq_head] = (uint8_t)code;
		keyq_head = (keyq_head + 1) % 64;
	}
}

/* Typing a name. The game reads the keys held down each frame, and waits
   for a key to come up before taking the next one, but on-screen keyboards
   send each key down and up at once, and a word at a time. So while a name
   is asked for, each key typed is held down for TAP_US, then released for
   TAP_US, one after the other. */
#define TAP_US 50000
static int text_on;
static uint8_t taps[64];
static int tap_head, tap_tail, tap_cur;     /* tap_cur: key held now, or 0 */
static uint64_t tap_next;                   /* when to release it / start the next */

static void tap_update(void)
{
	uint64_t now = plat_ticks_us();
	if (now < tap_next) return;
	if (tap_cur) {
		key_set(tap_cur, 0);
		tap_cur = 0;
		tap_next = now + TAP_US;
	} else if (tap_head != tap_tail) {
		tap_cur = taps[tap_tail];
		tap_tail = (tap_tail + 1) % 64;
		key_set(tap_cur, 1);
		tap_next = now + TAP_US;
	}
}

static void key_event(int code, int down)
{
	if (!code) return;
	if (text_on) {
		if (down && (tap_head + 1) % 64 != tap_tail) {
			taps[tap_head] = (uint8_t)code;
			tap_head = (tap_head + 1) % 64;
		} else if (!down && code != tap_cur) {
			key_set(code, 0);       /* a key held from before the name entry */
		}
		tap_update();
		return;
	}
	key_set(code, down);
}

/* ZOOP_TESTTEXT="NAME": typed when a name is asked for, every key down and
   up at once as on-screen keyboards do, then Enter */
static void test_text(void)
{
	const char *p = getenv("ZOOP_TESTTEXT");
	for (; p && *p; p++) {
		SDL_Scancode sc = SDL_GetScancodeFromKey(SDL_tolower((unsigned char)*p));
		key_event(dos_scancode(sc), 1);
		key_event(dos_scancode(sc), 0);
	}
	if (p) { key_event(0x1c, 1); key_event(0x1c, 0); }
}

/* Android: ZoopActivity.nameEntry(on, y) -- it makes sure a keyboard comes
   up (the system's, or its own if that can't show), y the text's middle as
   a fraction of the screen's height */
static void android_name_entry(int on, float y)
{
#ifdef __ANDROID__
	JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
	jobject act = (jobject)SDL_AndroidGetActivity();
	jclass cls;
	jmethodID m;
	if (!env || !act) return;
	cls = (*env)->GetObjectClass(env, act);
	m = (*env)->GetMethodID(env, cls, "nameEntry", "(ZF)V");
	if (m) (*env)->CallVoidMethod(env, act, m, (jboolean)(on ? 1 : 0), (jfloat)y);
	if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
	(*env)->DeleteLocalRef(env, cls);
	(*env)->DeleteLocalRef(env, act);
#else
	(void)on; (void)y;
#endif
}

void plat_text_input(int on, int x, int y, int w, int h)
{
	if (on == text_on) return;
	text_on = on;
	tap_head = tap_tail = 0;
	if (tap_cur) key_set(tap_cur, 0);
	tap_cur = 0;
	if (on) {
		/* where the name is, in window pixels (the 4:3 picture centred), so
		   the window can be moved up above the keyboard to show it */
		int ww = SCREEN_W, wh = SCREEN_H;
		float sc, ox, oy;
		SDL_Rect r;
		if (window) SDL_GetWindowSize(window, &ww, &wh);
		sc = (float)ww / SCREEN_W < (float)wh / SCREEN_H ? (float)ww / SCREEN_W : (float)wh / SCREEN_H;
		ox = (ww - SCREEN_W * sc) / 2;
		oy = (wh - SCREEN_H * sc) / 2;
		r.x = (int)(ox + x * sc);
		r.y = (int)(oy + y * sc);
		r.w = (int)(w * sc);
		r.h = (int)(h * sc);
		SDL_SetTextInputRect(&r);
		if (SDL_HasScreenKeyboardSupport()) SDL_StartTextInput();
		android_name_entry(1, wh > 0 ? (r.y + r.h / 2.0f) / wh : 0.5f);
		test_text();
	} else {
		if (SDL_HasScreenKeyboardSupport()) SDL_StopTextInput();
		android_name_entry(0, 0);
	}
}

/* ------------------------------------------------------------------ */
/* Touch controls: a d-pad and buttons drawn over the picture (in the
   side bars on wide screens). They press the keys the player has set up
   in the game, and the menu keys, as a keyboard would. Shown on Android,
   or anywhere once the screen has been touched. */

enum { T_UP, T_DOWN, T_LEFT, T_RIGHT, T_FIRE, T_ESC, T_PAUSE, T_COUNT };
static int touch_bind[T_COUNT][2] = {
	{ 0x48, 0x1e }, { 0x50, 0x2c }, { 0x4b, 0x33 }, { 0x4d, 0x34 },
	{ 0x1c, 0x1d }, { 0x01, 0 }, { 0x19, 0 }
};
static int touch_on;
static int touch_held[T_COUNT], pad_held[T_COUNT], java_held[T_COUNT];
static struct { SDL_FingerID id; float x, y; int used; } fingers[10];

typedef struct { float x, y, r; } Spot;
static Spot spot[T_COUNT + 1];          /* T_COUNT = the d-pad itself */

void plat_touch_bind(int up, int down, int left, int right, int fire, int pause)
{
	touch_bind[T_UP][1] = up; touch_bind[T_DOWN][1] = down;
	touch_bind[T_LEFT][1] = left; touch_bind[T_RIGHT][1] = right;
	touch_bind[T_FIRE][1] = fire; touch_bind[T_PAUSE][0] = pause;
}

/* A button of the touch controls or the gamepad changed: press or release
   its keys unless the other one still holds them */
static void virt_set(int *held, int k, int on)
{
	int was = touch_held[k] || pad_held[k] || java_held[k];
	held[k] = on;
	if ((touch_held[k] || pad_held[k] || java_held[k]) == was) return;
	if (touch_bind[k][0]) key_set(touch_bind[k][0], !was);
	if (touch_bind[k][1] && touch_bind[k][1] != touch_bind[k][0]) key_set(touch_bind[k][1], !was);
}

/* The gamepad as the keyboard, so it works in the menus and in play with
   the game's default keyboard controls (handhelds have no keyboard).
   D-pad / left stick: the direction keys. A, B, X, Y: Fire (and Enter, which
   skips the screens between levels). Start: Pause. Back/Select: Esc, which
   leaves a game and, on the title screen, quits; it is kept off the face
   buttons for that reason. */
static void pad_update(void)
{
	int want[T_COUNT] = { 0 }, k, ax, ay;
	if (pad) {
		ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
		ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
		want[T_UP] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -16000;
		want[T_DOWN] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > 16000;
		want[T_LEFT] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -16000;
		want[T_RIGHT] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > 16000;
		want[T_FIRE] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) ||
		               SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B) ||
		               SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X) ||
		               SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y);
		want[T_PAUSE] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START);
		want[T_ESC] = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK);
	}
	for (k = 0; k < T_COUNT; k++) {
		if (want[k] && touch_on) touch_on = 0;  /* playing with the pad: hide the touch controls */
		virt_set(pad_held, k, want[k]);
	}
}

static void touch_layout(int w, int h)
{
	float gw = h * 4.0f / 3, bar = (w - gw) / 2, cx, r;
	if (bar < h * 0.22f) bar = w * 0.2f;    /* no room at the sides: over the picture */
	cx = bar / 2;
	r = bar * 0.42f < h * 0.2f ? bar * 0.42f : h * 0.2f;
	spot[T_COUNT] = (Spot){ cx, h * 0.62f, r };
	spot[T_FIRE] = (Spot){ w - cx, h * 0.62f, r * 0.75f };
	spot[T_ESC] = (Spot){ cx, h * 0.12f, r * 0.35f };
	spot[T_PAUSE] = (Spot){ w - cx, h * 0.12f, r * 0.35f };
}

static void touch_update(void)
{
	int want[T_COUNT] = { 0 }, i, k, w, h;
	SDL_GetRendererOutputSize(renderer, &w, &h);
	touch_layout(w, h);
	for (i = 0; i < 10; i++) {
		float fx, fy, dx, dy;
		if (!fingers[i].used) continue;
		fx = fingers[i].x * w; fy = fingers[i].y * h;
		dx = fx - spot[T_COUNT].x; dy = fy - spot[T_COUNT].y;
		if (dx * dx + dy * dy < 2.5f * spot[T_COUNT].r * spot[T_COUNT].r) {
			if (dx * dx + dy * dy > 0.06f * spot[T_COUNT].r * spot[T_COUNT].r) {
				if (fabsf(dx) > fabsf(dy)) want[dx < 0 ? T_LEFT : T_RIGHT] = 1;
				else want[dy < 0 ? T_UP : T_DOWN] = 1;
			}
			continue;
		}
		for (k = T_FIRE; k < T_COUNT; k++) {
			float ex = fx - spot[k].x, ey = fy - spot[k].y, rr = spot[k].r * 1.5f;
			if (ex * ex + ey * ey < rr * rr) want[k] = 1;
		}
	}
	for (k = 0; k < T_COUNT; k++) virt_set(touch_held, k, want[k]);
}

static void touch_finger(SDL_TouchFingerEvent *f, int down)
{
	int i, free_slot = -1;
	touch_on = 1;
	for (i = 0; i < 10; i++) {
		if (fingers[i].used && fingers[i].id == f->fingerId) break;
		if (!fingers[i].used && free_slot < 0) free_slot = i;
	}
	if (i == 10) {
		if (!down || free_slot < 0) return;
		i = free_slot;
		fingers[i].id = f->fingerId;
	}
	fingers[i].used = down;
	fingers[i].x = f->x; fingers[i].y = f->y;
	touch_update();
}

static void touch_circle(float x, float y, float r, Uint8 a)
{
	SDL_Vertex v[3 * 24];
	int i;
	for (i = 0; i < 24; i++) {
		float a0 = i * 6.2831853f / 24, a1 = (i + 1) * 6.2831853f / 24;
		SDL_Vertex c = { { x, y }, { 255, 255, 255, a }, { 0, 0 } };
		v[i * 3] = c;
		v[i * 3 + 1] = c; v[i * 3 + 1].position.x = x + r * cosf(a0); v[i * 3 + 1].position.y = y + r * sinf(a0);
		v[i * 3 + 2] = c; v[i * 3 + 2].position.x = x + r * cosf(a1); v[i * 3 + 2].position.y = y + r * sinf(a1);
	}
	SDL_RenderGeometry(renderer, NULL, v, 3 * 24, NULL, 0);
}

static void touch_draw(void)
{
	int w, h, k;
	static const float dir[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
	Spot d;
	if (!touch_on) return;
	SDL_GetRendererOutputSize(renderer, &w, &h);
	touch_layout(w, h);
	SDL_RenderSetLogicalSize(renderer, 0, 0);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	d = spot[T_COUNT];
	touch_circle(d.x, d.y, d.r, 40);
	for (k = 0; k < 4; k++)
		touch_circle(d.x + dir[k][0] * d.r * 0.62f, d.y + dir[k][1] * d.r * 0.62f, d.r * 0.3f, touch_held[k] ? 160 : 70);
	for (k = T_FIRE; k < T_COUNT; k++)
		touch_circle(spot[k].x, spot[k].y, spot[k].r, touch_held[k] ? 160 : 60);
	SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);
}

static void toggle_fullscreen(void)
{
	Uint32 f = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP;
	SDL_SetWindowFullscreen(window, f ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
	SDL_ShowCursor(f ? SDL_ENABLE : SDL_DISABLE);
}

/* For testing without a keyboard: ZOOP_TESTKEYS="3000:+1c,3100:-1c,..." presses
   (+) and releases (-) DOS scan codes (hex) at times in ms after start. */
static void test_keys(void)
{
	static const char *p;
	static int init;
	static uint64_t start;
	if (!init) {
		init = 1;
		p = getenv("ZOOP_TESTKEYS");
		start = plat_ticks_us();
	}
	while (p && *p) {
		char *end;
		unsigned long t = strtoul(p, &end, 10);
		int down, code;
		if (*end != ':' || (end[1] != '+' && end[1] != '-')) { p = NULL; break; }
		if ((plat_ticks_us() - start) / 1000 < t) break;
		down = end[1] == '+';
		code = (int)strtol(end + 2, &end, 16);
		if (code > 0 && code < 128) key_event(code, down);
		p = *end == ',' ? end + 1 : NULL;
	}
}

/* ZOOP_TESTPAD="ms:+b,ms:-b,...": the same for a virtual game controller's
   buttons (SDL_GameControllerButton numbers, hex) */
static void test_pad(void)
{
	static const char *p;
	static int init;
	static uint64_t start;
	static SDL_Joystick *joy;
	if (!init) {
		SDL_VirtualJoystickDesc d;
		int idx;
		init = 1;
		p = getenv("ZOOP_TESTPAD");
		if (!p) return;
		SDL_zero(d);
		d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
		d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
		d.naxes = SDL_CONTROLLER_AXIS_MAX;
		d.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
		idx = SDL_JoystickAttachVirtualEx(&d);
		joy = idx >= 0 ? SDL_JoystickOpen(idx) : NULL;
		if (!joy) { p = NULL; return; }
		start = plat_ticks_us();
	}
	while (p && *p) {
		char *end;
		unsigned long t = strtoul(p, &end, 10);
		int down, b;
		if (*end != ':' || (end[1] != '+' && end[1] != '-')) { p = NULL; break; }
		if ((plat_ticks_us() - start) / 1000 < t) break;
		down = end[1] == '+';
		b = (int)strtol(end + 2, &end, 16);
		SDL_JoystickSetVirtualButton(joy, b, down);
		p = *end == ',' ? end + 1 : NULL;
	}
}

static void java_update(void);
static void pause_wait(void);

void plat_pump(void)
{
	SDL_Event e;
	pause_wait();
	java_update();
	test_keys();
	test_pad();
	while (SDL_PollEvent(&e)) {
		switch (e.type) {
		case SDL_QUIT:
			quit = 1;
			break;
		case SDL_KEYDOWN:
			if ((e.key.keysym.scancode == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT)) ||
			    e.key.keysym.scancode == SDL_SCANCODE_F11) {
				if (!e.key.repeat) toggle_fullscreen();
				break;
			}
			if (!e.key.repeat) key_event(dos_scancode(e.key.keysym.scancode), 1);
			break;
		case SDL_KEYUP:
			key_event(dos_scancode(e.key.keysym.scancode), 0);
			break;
#ifndef __ANDROID__     /* (Android: TouchControls.java, over the game) */
		case SDL_FINGERDOWN:
		case SDL_FINGERMOTION:
			touch_finger(&e.tfinger, 1);
			break;
		case SDL_FINGERUP:
			touch_finger(&e.tfinger, 0);
			break;
#endif
		case SDL_CONTROLLERDEVICEADDED:
			if (!pad) pad = SDL_GameControllerOpen(e.cdevice.which);
			break;
		case SDL_CONTROLLERDEVICEREMOVED:
			if (pad && e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))) {
				SDL_GameControllerClose(pad);
				pad = NULL;
			}
			break;
		}
	}
	pad_update();
	if (text_on) tap_update();
}

/* ------------------------------------------------------------------ */
/* Android: the touch controls (TouchControls.java) send which of their
   buttons are held, as a bit per T_ button, and pause the game while their
   settings or layout editor are open. */

static SDL_atomic_t java_mask, java_pause;

#ifdef __ANDROID__
JNIEXPORT void JNICALL Java_io_github_wootbeer_zoop_TouchControls_nativeButtons(JNIEnv *env, jclass cls, jint mask)
{
	(void)env; (void)cls;
	SDL_AtomicSet(&java_mask, mask);
}

JNIEXPORT void JNICALL Java_io_github_wootbeer_zoop_TouchControls_nativePause(JNIEnv *env, jclass cls, jboolean on)
{
	(void)env; (void)cls;
	SDL_AtomicSet(&java_pause, on ? 1 : 0);
}
#endif

static void java_update(void)
{
	int mask = SDL_AtomicGet(&java_mask), k;
	for (k = 0; k < T_COUNT; k++) virt_set(java_held, k, (mask >> k) & 1);
}

static void pause_wait(void)
{
	uint64_t start;
	SDL_Event e;
	if (!SDL_AtomicGet(&java_pause)) return;
	start = plat_ticks_us();
	paused = 1;
	if (audio) SDL_PauseAudioDevice(audio, 1);
	while (SDL_AtomicGet(&java_pause) && !quit) {
		while (SDL_PollEvent(&e))
			if (e.type == SDL_QUIT) quit = 1;
		SDL_Delay(16);
	}
	pause_us += plat_ticks_us() - start;
	paused = 0;
	if (audio) SDL_PauseAudioDevice(audio, 0);
}

void plat_mouse(int *x, int *y, int *buttons)
{
	int wx, wy;
	float lx, ly;
	Uint32 b = SDL_GetMouseState(&wx, &wy);
	SDL_RenderWindowToLogical(renderer, wx, wy, &lx, &ly);
	*x = lx < 0 ? 0 : lx >= SCREEN_W ? SCREEN_W - 1 : (int)lx;
	*y = ly < 0 ? 0 : ly >= SCREEN_H ? SCREEN_H - 1 : (int)ly;
	*buttons = (b & SDL_BUTTON_LMASK ? 1 : 0) | (b & SDL_BUTTON_RMASK ? 2 : 0);
}

void plat_joystick(int *x, int *y, int *buttons, int *present)
{
	int ax, ay;
	*present = pad != NULL;
	*x = *y = *buttons = 0;
	if (!pad) return;
	ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
	ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
	if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) ax = -32768;
	if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) ax = 32767;
	if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP)) ay = -32768;
	if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) ay = 32767;
	*x = ax / 256;
	*y = ay / 256;
	*buttons = (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) ? 1 : 0) |
	           (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B) ? 2 : 0);
}

int plat_quit_requested(void)
{
	return quit;
}

/* ------------------------------------------------------------------ */
/* Screen                                                              */

void plat_dac_changed(void)
{
	rgb_dirty = 1;
}

void plat_present(void)
{
	uint64_t now = plat_ticks_us();
	void *pixels;
	int pitch, x, y;
	plat_pump();
	/* the game calls this from its wait loops; no more often than 120 times a second */
	if (now - last_present < 8000) {
		SDL_Delay(1);
		return;
	}
	last_present = now;
	if (rgb_dirty) {
		int i;
		for (i = 0; i < 256; i++) {
			uint32_t r = plat_dac[i * 3] & 63, g = plat_dac[i * 3 + 1] & 63, b = plat_dac[i * 3 + 2] & 63;
			rgb[i] = 0xff000000u | (r << 18 | (r >> 4) << 16) | (g << 10 | (g >> 4) << 8) | (b << 2 | b >> 4);
		}
		rgb_dirty = 0;
	}
	if (SDL_LockTexture(texture, NULL, &pixels, &pitch) == 0) {
		for (y = 0; y < SCREEN_H; y++) {
			uint32_t *d = (uint32_t *)((uint8_t *)pixels + y * pitch);
			const uint8_t *s = plat_vram + y * SCREEN_W;
			for (x = 0; x < SCREEN_W; x++) d[x] = rgb[s[x]];
		}
		SDL_UnlockTexture(texture);
	}
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, texture, NULL, NULL);
	touch_draw();
	SDL_RenderPresent(renderer);
}

/* ------------------------------------------------------------------ */

int plat_init(int argc, char **argv)
{
	SDL_AudioSpec want, have;
	int fullscreen = 0, i;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 0;
	}
	if (!pick_game_dir(argc, argv)) {
#ifdef __ANDROID__
		char msg[1024];
		snprintf(msg, sizeof msg, "The Zoop game files were not found.\n\n"
			"Copy the GFX and SFX folders (and SAMPLE.OPL / SAMPLE.AD) from your copy of Zoop to\n%s\n"
			"(Android/data/<this app>/files on the phone's storage), then start Zoop again.",
			SDL_AndroidGetExternalStoragePath() ? SDL_AndroidGetExternalStoragePath() : "?");
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zoop", msg, NULL);
#else
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zoop",
			"The Zoop game files were not found.\n\n"
			"Put the GFX and SFX folders (and SAMPLE.OPL / SAMPLE.AD) from your copy of Zoop "
			"next to the program, in a Zoop95 folder next to it, or give the folder on the command line.", NULL);
#endif
		return 0;
	}
	{
		char *pref = SDL_GetPrefPath("ZoopDecomp", "Zoop");
		if (pref) {
			snprintf(save_dir, sizeof save_dir, "%s", pref);
			SDL_free(pref);
		}
	}
	for (i = 1; i < argc; i++)
		if (!strcmp(argv[i], "--fullscreen")) fullscreen = 1;
	if (getenv("SteamDeck")) fullscreen = 1;
#ifdef __ANDROID__
	fullscreen = 1;
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");     /* Back is Esc */
#endif
	if (getenv("ZOOP_TOUCH")) touch_on = 1;
	/* touches drive the on-screen controls, not the game's mouse */
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	window = SDL_CreateWindow("Zoop", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_W * 2, SCREEN_H * 2,
		SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
	if (!window) return 0;
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
	if (!renderer) return 0;
	SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);
	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
	if (fullscreen) SDL_ShowCursor(SDL_DISABLE);

	SDL_zero(want);
	want.freq = AIL_PORT_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 1024;
	want.callback = audio_cb;
	audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (audio) SDL_PauseAudioDevice(audio, 0);

	timer_run = 1;
	timer_thread = SDL_CreateThread(timer_main, "timer", NULL);
	return 1;
}

void plat_shutdown(void)
{
	timer_run = 0;
	if (timer_thread) SDL_WaitThread(timer_thread, NULL);
	if (audio) SDL_CloseAudioDevice(audio);
	audio = 0;
	if (pad) SDL_GameControllerClose(pad);
	SDL_Quit();
}

int main(int argc, char *argv[])
{
	return port_main(argc, argv);
}
