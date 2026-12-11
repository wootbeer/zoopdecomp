/*
 * Miles AIL 3.03, the parts Zoop uses, for the port. See ail.h.
 *
 * XMIDI plays at 120 ticks a second, as in AIL: the delays in an XMI file
 * are in 120ths of a second and the tempo events only say how long a beat is.
 * Note ons carry their length, so each sequence keeps a list of the notes to
 * turn off. FOR/NEXT loops (controllers 116/117) are followed.
 */
#include "ail.h"
#include "opl3.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TIMERS    16
#define MAX_SEQS      32
#define MAX_NOTEOFFS  64
#define FOR_NEST      4
#define OPL_VOICES    18
#define WAVE_VOICES   16
#define TICK_RATE     120
#define PERCUSS_CHAN  9

#define CTL_VOLUME      7
#define CTL_PAN         10
#define CTL_EXPRESSION  11
#define CTL_CHAN_LOCK   110
#define CTL_BANK_SEL    114
#define CTL_FOR_LOOP    116
#define CTL_NEXT_LOOP   117
#define CTL_RESET_CTLS  121
#define CTL_NOTES_OFF   123

/* ------------------------------------------------------------------ */
/* Timers                                                              */

static struct {
	int used, running;
	AILTIMERCB fn;
	ULONG user;
	uint64_t period_us, next_us;
} timers[MAX_TIMERS];

static uint64_t timer_clock;

HTIMER cdecl AIL_register_timer(AILTIMERCB fn)
{
	int i;
	for (i = 0; i < MAX_TIMERS; i++) {
		if (!timers[i].used) {
			memset(&timers[i], 0, sizeof timers[i]);
			timers[i].fn = fn;
			timers[i].period_us = 1000000 / 60;
			timers[i].used = 1;
			return i;
		}
	}
	return -1;
}

ULONG cdecl AIL_set_timer_user(HTIMER t, ULONG user)
{
	ULONG old;
	if (t < 0 || t >= MAX_TIMERS) return 0;
	old = timers[t].user;
	timers[t].user = user;
	return old;
}

void cdecl AIL_set_timer_period(HTIMER t, ULONG us)
{
	if (t < 0 || t >= MAX_TIMERS || us == 0) return;
	timers[t].period_us = us;
}

void cdecl AIL_set_timer_frequency(HTIMER t, ULONG hz)
{
	if (hz) AIL_set_timer_period(t, 1000000 / hz);
}

void cdecl AIL_start_timer(HTIMER t)
{
	if (t < 0 || t >= MAX_TIMERS || !timers[t].used) return;
	timers[t].next_us = timer_clock + timers[t].period_us;
	timers[t].running = 1;
}

void cdecl AIL_stop_timer(HTIMER t)
{
	if (t >= 0 && t < MAX_TIMERS) timers[t].running = 0;
}

void cdecl AIL_release_timer_handle(HTIMER t)
{
	if (t >= 0 && t < MAX_TIMERS) timers[t].running = timers[t].used = 0;
}

void cdecl AIL_release_all_timers(void)
{
	int i;
	for (i = 0; i < MAX_TIMERS; i++) timers[i].running = timers[i].used = 0;
}

void AIL_port_service_timers(uint64_t now_us)
{
	int i;
	timer_clock = now_us;
	for (i = 0; i < MAX_TIMERS; i++) {
		if (!timers[i].running) continue;
		/* more than a quarter second behind (a breakpoint, a sleep): don't race to catch up */
		if (now_us > timers[i].next_us + 250000)
			timers[i].next_us = now_us;
		while (timers[i].running && now_us >= timers[i].next_us) {
			timers[i].fn(timers[i].user);
			timers[i].next_us += timers[i].period_us;
		}
	}
}

/* ------------------------------------------------------------------ */
/* Drivers                                                             */

struct ail_synth {
	const uint8_t *lib;          /* the wave library file image */
	const WAVE_ENTRY *entries;
	int n_entries;
	int polyphony;
};

struct ail_mdi {
	int dummy;
	struct ail_synth *synth;
};

struct ail_dig {
	int dummy;
};

static struct ail_mdi the_mdi;
static struct ail_dig the_dig;
static int mdi_installed, dig_installed;

/* Global timbre library: SAMPLE.OPL (OPL3 driver) or SAMPLE.AD (OPL2) */
static uint8_t *gtl;
static long gtl_size;

static opl3_chip opl;

static int music_level = 256, effects_level = 256;
static int xmidi_master = 127, digital_master = 127;

void cdecl AIL_startup(void)
{
}

void cdecl AIL_shutdown(void)
{
	AIL_release_all_timers();
}

LONG cdecl AIL_set_preference(ULONG number, LONG value)
{
	(void)number; (void)value;
	return 0;
}

static void opl_init(void);

LONG cdecl AIL_install_MDI_INI(HMDIDRIVER *mdi)
{
	if (!gtl) gtl = plat_load_file("SAMPLE.OPL", &gtl_size);
	if (!gtl) gtl = plat_load_file("SAMPLE.AD", &gtl_size);
	plat_audio_lock();
	opl_init();
	mdi_installed = 1;
	plat_audio_unlock();
	*mdi = &the_mdi;
	return AIL_INIT_SUCCESS;
}

LONG cdecl AIL_install_DIG_INI(HDIGDRIVER *dig)
{
	dig_installed = 1;
	*dig = &the_dig;
	return AIL_INIT_SUCCESS;
}

void cdecl AIL_uninstall_MDI_driver(HMDIDRIVER mdi)
{
	(void)mdi;
	mdi_installed = 0;
}

void cdecl AIL_uninstall_DIG_driver(HDIGDRIVER dig)
{
	(void)dig;
	dig_installed = 0;
}

static const uint8_t *gtl_timbre(int bank, int patch)
{
	long p = 0;
	if (!gtl) return NULL;
	while (p + 6 <= gtl_size) {
		int tp = gtl[p], tb = gtl[p + 1];
		uint32_t off;
		if (tp == 0xff && tb == 0xff) break;
		off = gtl[p + 2] | gtl[p + 3] << 8 | gtl[p + 4] << 16 | (uint32_t)gtl[p + 5] << 24;
		if (tb == bank && tp == patch && off + 14 <= (uint32_t)gtl_size)
			return gtl + off + 2;   /* skip the size word: transpose, then the registers */
		p += 6;
	}
	return NULL;
}

/* ------------------------------------------------------------------ */
/* Sequences                                                           */

typedef struct {
	int program, bank;
	int volume, expression, pan;
	int bend;                       /* -8192..8191 */
	const uint8_t *timbre;          /* OPL timbre, or NULL */
	const WAVE_ENTRY *wave;         /* wave library entry, or NULL */
} CHANNEL;

struct ail_seq {
	int used;
	ULONG status;
	const uint8_t *evnt;
	uint32_t len, pos;
	uint32_t wait;
	int loop_count;
	int effects;                    /* uses channel locking: a sound effect, not music */
	CHANNEL ch[16];
	struct { int chan, note; uint32_t ticks; } off[MAX_NOTEOFFS];
	int n_off;
	struct { uint32_t pos; int count; } loop[FOR_NEST];
	int n_loop;
	double volume, vol_target, vol_step;
	struct ail_synth *synth;
};

static struct ail_seq seqs[MAX_SEQS];

/* OPL voices */
static const uint8_t op_offset[9] = { 0, 1, 2, 8, 9, 10, 16, 17, 18 };

static struct {
	int on;
	struct ail_seq *seq;
	int chan, note, key;
	int vel;
	const uint8_t *timbre;
	uint32_t age;
} voice[OPL_VOICES];
static uint32_t voice_clock;

/* sample voices */
static struct {
	int on;
	struct ail_seq *seq;
	int chan, note, vel;
	const uint8_t *data;
	uint32_t len;
	int bits16, sign;
	uint64_t pos;                   /* 32.32 */
	uint64_t step;
	uint32_t age;
} wvoice[WAVE_VOICES];

static void opl_write(int reg, int val)
{
	OPL3_WriteReg(&opl, (uint16_t)reg, (uint8_t)val);
}

static void opl_init(void)
{
	int i;
	OPL3_Reset(&opl, AIL_PORT_RATE);
	opl_write(0x105, 1);    /* OPL3 mode */
	opl_write(0x104, 0);    /* two-operator voices only */
	opl_write(0x01, 0x20);  /* waveform select */
	opl_write(0xbd, 0);     /* no rhythm mode */
	for (i = 0; i < OPL_VOICES; i++) voice[i].on = 0;
}

static double chan_gain(struct ail_seq *s, int chan, int vel)
{
	CHANNEL *c = &s->ch[chan];
	double g = (vel / 127.0) * (c->volume / 127.0) * (c->expression / 127.0) * (s->volume / 127.0);
	g *= (s->effects ? effects_level : music_level) / 256.0;
	g *= xmidi_master / 127.0;
	return g;
}

static void voice_level(int v)
{
	int bank = v / 9, c = v % 9;
	int base = bank * 0x100;
	int mod = op_offset[c], car = op_offset[c] + 3;
	const uint8_t *t = voice[v].timbre;
	double g = chan_gain(voice[v].seq, voice[v].chan, voice[v].vel);
	int att, tl;
	att = g <= 0.0001 ? 63 : (int)(-20.0 * log10(g) / 0.75 + 0.5);
	if (att > 63) att = 63;
	tl = (t[8] & 0x3f) + att;
	opl_write(base + 0x40 + car, (t[8] & 0xc0) | (tl > 63 ? 63 : tl));
	if (t[6] & 1) {         /* additive: the modulator is heard too */
		tl = (t[2] & 0x3f) + att;
		opl_write(base + 0x40 + mod, (t[2] & 0xc0) | (tl > 63 ? 63 : tl));
	} else {
		opl_write(base + 0x40 + mod, t[2]);
	}
}

static void voice_pan(int v)
{
	int bank = v / 9, c = v % 9;
	int pan = voice[v].seq->ch[voice[v].chan].pan;
	int lr = pan < 40 ? 0x10 : pan > 88 ? 0x20 : 0x30;
	opl_write(bank * 0x100 + 0xc0 + c, (voice[v].timbre[6] & 0x0f) | lr);
}

static void voice_freq(int v, int keyon)
{
	int bank = v / 9, c = v % 9;
	int base = bank * 0x100;
	double semis = voice[v].key + voice[v].seq->ch[voice[v].chan].bend * 2.0 / 8192.0;
	double f = 440.0 * pow(2.0, (semis - 69.0) / 12.0);
	int block, fnum = 0;
	for (block = 0; block < 8; block++) {
		fnum = (int)(f * (double)(1 << (20 - block)) / 49716.0 + 0.5);
		if (fnum < 1024) break;
	}
	if (block > 7) { block = 7; fnum = 1023; }
	opl_write(base + 0xa0 + c, fnum & 0xff);
	opl_write(base + 0xb0 + c, (keyon ? 0x20 : 0) | (block << 2) | (fnum >> 8));
}

static void voice_off(int v)
{
	int bank = v / 9, c = v % 9;
	if (!voice[v].on) return;
	opl_write(bank * 0x100 + 0xb0 + c, 0);   /* key off, keep it quiet */
	voice[v].on = 0;
	voice[v].age = voice_clock++;
}

static void fm_note_on(struct ail_seq *s, int chan, int note, int vel)
{
	const uint8_t *t;
	int v, best = -1, key = note;
	uint32_t oldest = 0xffffffffu;
	int bank, c, base, mod, car;

	if (chan == PERCUSS_CHAN) {
		t = gtl_timbre(127, note);
		if (!t) return;
		if (t[0]) key = t[0];           /* drums play at a fixed note */
	} else {
		t = s->ch[chan].timbre;
		if (!t) return;
		key = note + (int8_t)t[0];
	}
	/* a free voice, the one off longest; else the oldest one playing */
	for (v = 0; v < OPL_VOICES; v++)
		if (!voice[v].on && voice[v].age < oldest) { oldest = voice[v].age; best = v; }
	if (best < 0) {
		for (v = 0; v < OPL_VOICES; v++)
			if (voice[v].age < oldest) { oldest = voice[v].age; best = v; }
		voice_off(best);
	}
	v = best;
	bank = v / 9; c = v % 9; base = bank * 0x100;
	mod = op_offset[c]; car = mod + 3;
	voice[v].on = 1;
	voice[v].seq = s;
	voice[v].chan = chan;
	voice[v].note = note;
	voice[v].key = key;
	voice[v].vel = vel;
	voice[v].timbre = t;
	voice[v].age = voice_clock++;
	opl_write(base + 0xb0 + c, 0);
	opl_write(base + 0x20 + mod, t[1]);
	opl_write(base + 0x60 + mod, t[3]);
	opl_write(base + 0x80 + mod, t[4]);
	opl_write(base + 0xe0 + mod, t[5] & 7);
	opl_write(base + 0x20 + car, t[7]);
	opl_write(base + 0x60 + car, t[9]);
	opl_write(base + 0x80 + car, t[10]);
	opl_write(base + 0xe0 + car, t[11] & 7);
	voice_pan(v);
	voice_level(v);
	voice_freq(v, 1);
}

static const WAVE_ENTRY *wave_find(struct ail_synth *ws, int bank, int patch)
{
	int i;
	if (!ws) return NULL;
	for (i = 0; i < ws->n_entries; i++)
		if (ws->entries[i].bank == bank && ws->entries[i].patch == patch)
			return &ws->entries[i];
	return NULL;
}

static void wave_note_on(struct ail_seq *s, int chan, int note, int vel)
{
	const WAVE_ENTRY *e = s->ch[chan].wave;
	int v, best = -1, limit = s->synth->polyphony;
	uint32_t oldest = 0xffffffffu;
	double rate;
	if (limit > WAVE_VOICES) limit = WAVE_VOICES;
	for (v = 0; v < limit; v++)
		if (!wvoice[v].on && wvoice[v].age < oldest) { oldest = wvoice[v].age; best = v; }
	if (best < 0)
		for (v = 0; v < limit; v++)
			if (wvoice[v].age < oldest) { oldest = wvoice[v].age; best = v; }
	if (best < 0) return;
	v = best;
	rate = e->playback_rate;
	if (e->root_key >= 0) rate *= pow(2.0, (note - e->root_key) / 12.0);
	wvoice[v].on = 1;
	wvoice[v].seq = s;
	wvoice[v].chan = chan;
	wvoice[v].note = note;
	wvoice[v].vel = vel;
	wvoice[v].data = s->synth->lib + e->file_offset;
	wvoice[v].bits16 = e->format == DIG_F_MONO_16 || e->format == DIG_F_STEREO_16;
	wvoice[v].sign = (e->flags & DIG_PCM_SIGN) != 0;
	wvoice[v].len = e->size >> wvoice[v].bits16;
	wvoice[v].pos = 0;
	wvoice[v].step = (uint64_t)(rate / AIL_PORT_RATE * 4294967296.0);
	wvoice[v].age = voice_clock++;
}

static void note_off(struct ail_seq *s, int chan, int note)
{
	int v;
	for (v = 0; v < OPL_VOICES; v++)
		if (voice[v].on && voice[v].seq == s && voice[v].chan == chan && voice[v].note == note) {
			voice_off(v);
			break;
		}
	/* samples play to their end, as the wave synthesizer's one-shot effects do */
}

static void all_notes_off(struct ail_seq *s, int stop_samples)
{
	int v;
	for (v = 0; v < OPL_VOICES; v++)
		if (voice[v].on && voice[v].seq == s) voice_off(v);
	if (stop_samples)
		for (v = 0; v < WAVE_VOICES; v++)
			if (wvoice[v].on && wvoice[v].seq == s) wvoice[v].on = 0;
	s->n_off = 0;
}

static void reset_channels(struct ail_seq *s)
{
	int i;
	for (i = 0; i < 16; i++) {
		CHANNEL *c = &s->ch[i];
		memset(c, 0, sizeof *c);
		c->volume = 127;
		c->expression = 127;
		c->pan = 64;
		c->timbre = gtl_timbre(0, 0);
	}
}

static void set_program(struct ail_seq *s, int chan, int program)
{
	CHANNEL *c = &s->ch[chan];
	c->program = program;
	c->wave = wave_find(s->synth, c->bank, program);
	c->timbre = gtl_timbre(c->bank, program);
	if (!c->timbre && c->bank != 0) c->timbre = gtl_timbre(0, program);
}

static void controller(struct ail_seq *s, int chan, int ctl, int val)
{
	CHANNEL *c = &s->ch[chan];
	int v;
	switch (ctl) {
	case CTL_VOLUME:
	case CTL_EXPRESSION:
		if (ctl == CTL_VOLUME) c->volume = val; else c->expression = val;
		for (v = 0; v < OPL_VOICES; v++)
			if (voice[v].on && voice[v].seq == s && voice[v].chan == chan) voice_level(v);
		break;
	case CTL_PAN:
		c->pan = val;
		for (v = 0; v < OPL_VOICES; v++)
			if (voice[v].on && voice[v].seq == s && voice[v].chan == chan) voice_pan(v);
		break;
	case CTL_CHAN_LOCK:
		s->effects = 1;
		break;
	case CTL_BANK_SEL:
		c->bank = val;
		break;
	case CTL_FOR_LOOP:
		if (s->n_loop < FOR_NEST) {
			s->loop[s->n_loop].pos = s->pos;
			s->loop[s->n_loop].count = val;
			s->n_loop++;
		}
		break;
	case CTL_NEXT_LOOP:
		if (val >= 64 && s->n_loop > 0) {
			int k = s->n_loop - 1;
			if (s->loop[k].count == 0) {
				s->pos = s->loop[k].pos;           /* forever */
			} else if (--s->loop[k].count > 0) {
				s->pos = s->loop[k].pos;
			} else {
				s->n_loop--;
			}
		}
		break;
	case CTL_RESET_CTLS:
		c->volume = 127; c->expression = 127; c->pan = 64; c->bend = 0;
		break;
	case CTL_NOTES_OFF:
		for (v = 0; v < OPL_VOICES; v++)
			if (voice[v].on && voice[v].seq == s && voice[v].chan == chan) voice_off(v);
		break;
	}
}

static uint32_t read_vlq(struct ail_seq *s)
{
	uint32_t n = 0;
	while (s->pos < s->len) {
		uint8_t b = s->evnt[s->pos++];
		n = (n << 7) | (b & 0x7f);
		if (!(b & 0x80)) break;
	}
	return n;
}

static void sequence_ended(struct ail_seq *s)
{
	if (s->loop_count != 1) {
		if (s->loop_count > 1) s->loop_count--;
		s->pos = 0;
		s->n_loop = 0;
		return;
	}
	all_notes_off(s, 0);
	s->status = SEQ_DONE;
}

/* events up to the next delay */
static void run_events(struct ail_seq *s)
{
	while (s->status == SEQ_PLAYING) {
		uint8_t st;
		int chan;
		if (s->pos >= s->len) { sequence_ended(s); return; }
		st = s->evnt[s->pos];
		if (st < 0x80) {
			uint32_t d = 0;
			while (s->pos < s->len && s->evnt[s->pos] < 0x80) d += s->evnt[s->pos++];
			s->wait = d;
			return;
		}
		s->pos++;
		chan = st & 15;
		switch (st & 0xf0) {
		case 0x80:
			note_off(s, chan, s->evnt[s->pos]);
			s->pos += 2;
			break;
		case 0x90: {
			int note = s->evnt[s->pos], vel = s->evnt[s->pos + 1];
			uint32_t dur;
			s->pos += 2;
			dur = read_vlq(s);
			if (vel == 0) { note_off(s, chan, note); break; }
			if (s->ch[chan].wave && chan != PERCUSS_CHAN)
				wave_note_on(s, chan, note, vel);
			else
				fm_note_on(s, chan, note, vel);
			if (s->n_off < MAX_NOTEOFFS) {
				s->off[s->n_off].chan = chan;
				s->off[s->n_off].note = note;
				s->off[s->n_off].ticks = dur;
				s->n_off++;
			}
			break;
		}
		case 0xa0:
			s->pos += 2;
			break;
		case 0xb0:
			controller(s, chan, s->evnt[s->pos], s->evnt[s->pos + 1]);
			s->pos += 2;
			break;
		case 0xc0:
			set_program(s, chan, s->evnt[s->pos]);
			s->pos += 1;
			break;
		case 0xd0:
			s->pos += 1;
			break;
		case 0xe0: {
			int v;
			s->ch[chan].bend = (s->evnt[s->pos] | s->evnt[s->pos + 1] << 7) - 8192;
			s->pos += 2;
			for (v = 0; v < OPL_VOICES; v++)
				if (voice[v].on && voice[v].seq == s && voice[v].chan == chan) voice_freq(v, 1);
			break;
		}
		default:
			if (st == 0xff) {
				int type = s->evnt[s->pos];
				uint32_t n;
				s->pos++;
				n = read_vlq(s);
				s->pos += n;
				if (type == 0x2f) { sequence_ended(s); return; }
			} else if (st == 0xf0 || st == 0xf7) {
				uint32_t n = read_vlq(s);
				s->pos += n;
			}
			break;
		}
	}
}

static void sequence_tick(struct ail_seq *s)
{
	int i;
	/* volume ramps */
	if (s->vol_step != 0) {
		s->volume += s->vol_step;
		if ((s->vol_step > 0 && s->volume >= s->vol_target) || (s->vol_step < 0 && s->volume <= s->vol_target)) {
			s->volume = s->vol_target;
			s->vol_step = 0;
		}
		for (i = 0; i < OPL_VOICES; i++)
			if (voice[i].on && voice[i].seq == s) voice_level(i);
	}
	/* notes that are over */
	for (i = 0; i < s->n_off; ) {
		if (s->off[i].ticks == 0) {
			note_off(s, s->off[i].chan, s->off[i].note);
			s->off[i] = s->off[--s->n_off];
		} else {
			s->off[i].ticks--;
			i++;
		}
	}
	if (s->wait > 0) s->wait--;
	if (s->wait == 0) run_events(s);
}

HSEQUENCE cdecl AIL_allocate_sequence_handle(HMDIDRIVER mdi)
{
	int i;
	(void)mdi;
	plat_audio_lock();
	for (i = 0; i < MAX_SEQS; i++) {
		if (!seqs[i].used) {
			memset(&seqs[i], 0, sizeof seqs[i]);
			seqs[i].used = 1;
			seqs[i].status = SEQ_DONE;
			plat_audio_unlock();
			return &seqs[i];
		}
	}
	plat_audio_unlock();
	return NULL;
}

void cdecl AIL_release_sequence_handle(HSEQUENCE s)
{
	if (!s) return;
	plat_audio_lock();
	all_notes_off(s, 1);
	s->used = 0;
	s->status = SEQ_FREE;
	plat_audio_unlock();
}

static uint32_t be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

/* Find sequence number `num` in an XMIDI file image: its EVNT chunk */
static const uint8_t *find_events(const uint8_t *p, int num, uint32_t *len)
{
	const uint8_t *end;
	uint32_t n;
	int index = 0;
	/* FORM XDIR (optional) then CAT XMID, or just FORM XMID */
	if (!memcmp(p, "FORM", 4) && !memcmp(p + 8, "XDIR", 4))
		p += 8 + ((be32(p + 4) + 1) & ~1u);
	if (!memcmp(p, "CAT ", 4)) {
		end = p + 8 + be32(p + 4);
		p += 12;
	} else {
		end = p + 8 + be32(p + 4);
	}
	while (p + 12 <= end) {
		n = be32(p + 4);
		if (!memcmp(p, "FORM", 4) && !memcmp(p + 8, "XMID", 4)) {
			if (index++ == num) {
				const uint8_t *q = p + 12, *qe = p + 8 + n;
				while (q + 8 <= qe) {
					uint32_t cn = be32(q + 4);
					if (!memcmp(q, "EVNT", 4)) { *len = cn; return q + 8; }
					q += 8 + ((cn + 1) & ~1u);
				}
				return NULL;
			}
		}
		p += 8 + ((n + 1) & ~1u);
	}
	return NULL;
}

LONG cdecl AIL_init_sequence(HSEQUENCE s, void *start, LONG num)
{
	uint32_t len = 0;
	const uint8_t *ev;
	if (!s || !start) return 0;
	ev = find_events((const uint8_t *)start, num, &len);
	plat_audio_lock();
	all_notes_off(s, 1);
	if (!ev) {
		s->status = SEQ_DONE;
		plat_audio_unlock();
		return 0;
	}
	s->evnt = ev;
	s->len = len;
	s->pos = 0;
	s->wait = 0;
	s->n_loop = 0;
	s->loop_count = 1;
	s->effects = 0;
	s->volume = s->vol_target = 127;
	s->vol_step = 0;
	s->synth = the_mdi.synth;
	reset_channels(s);
	s->status = SEQ_STOPPED;
	plat_audio_unlock();
	return 1;
}

void cdecl AIL_start_sequence(HSEQUENCE s)
{
	if (!s || !s->evnt) return;
	plat_audio_lock();
	all_notes_off(s, 0);
	s->pos = 0;
	s->wait = 0;
	s->n_loop = 0;
	reset_channels(s);
	s->status = SEQ_PLAYING;
	plat_audio_unlock();
}

void cdecl AIL_stop_sequence(HSEQUENCE s)
{
	if (!s) return;
	plat_audio_lock();
	if (s->status == SEQ_PLAYING) {
		all_notes_off(s, 0);
		s->status = SEQ_STOPPED;
	}
	plat_audio_unlock();
}

void cdecl AIL_resume_sequence(HSEQUENCE s)
{
	if (!s) return;
	plat_audio_lock();
	if (s->status == SEQ_STOPPED && s->evnt) s->status = SEQ_PLAYING;
	plat_audio_unlock();
}

void cdecl AIL_end_sequence(HSEQUENCE s)
{
	if (!s) return;
	plat_audio_lock();
	all_notes_off(s, 0);
	s->status = SEQ_DONE;
	plat_audio_unlock();
}

void cdecl AIL_set_sequence_volume(HSEQUENCE s, LONG volume, LONG ms)
{
	int i;
	if (!s) return;
	if (volume < 0) volume = 0;
	if (volume > 127) volume = 127;
	plat_audio_lock();
	s->vol_target = volume;
	if (ms <= 0) {
		s->volume = volume;
		s->vol_step = 0;
		for (i = 0; i < OPL_VOICES; i++)
			if (voice[i].on && voice[i].seq == s) voice_level(i);
	} else {
		double ticks = ms * TICK_RATE / 1000.0;
		s->vol_step = (volume - s->volume) / (ticks < 1 ? 1 : ticks);
	}
	plat_audio_unlock();
}

void cdecl AIL_set_sequence_loop_count(HSEQUENCE s, LONG n)
{
	if (s) s->loop_count = n;
}

ULONG cdecl AIL_sequence_status(HSEQUENCE s)
{
	return s ? s->status : SEQ_DONE;
}

HWAVESYNTH cdecl AIL_create_wave_synthesizer(HDIGDRIVER dig, HMDIDRIVER mdi, void *wave_lib, LONG polyphony)
{
	struct ail_synth *ws;
	const WAVE_ENTRY *e;
	(void)dig;
	if (!wave_lib || !mdi) return NULL;
	ws = (struct ail_synth *)calloc(1, sizeof *ws);
	if (!ws) return NULL;
	ws->lib = (const uint8_t *)wave_lib;
	ws->entries = e = (const WAVE_ENTRY *)wave_lib;
	while (e->bank != -1) e++;
	ws->n_entries = (int)(e - ws->entries);
	ws->polyphony = polyphony > 0 ? polyphony : WAVE_VOICES;
	plat_audio_lock();
	mdi->synth = ws;
	plat_audio_unlock();
	return ws;
}

void cdecl AIL_destroy_wave_synthesizer(HWAVESYNTH ws)
{
	int i;
	if (!ws) return;
	plat_audio_lock();
	for (i = 0; i < MAX_SEQS; i++) if (seqs[i].synth == ws) seqs[i].synth = NULL;
	for (i = 0; i < WAVE_VOICES; i++) wvoice[i].on = 0;
	if (the_mdi.synth == ws) the_mdi.synth = NULL;
	plat_audio_unlock();
	free(ws);
}

void AIL_port_set_levels(int music, int effects)
{
	int i;
	plat_audio_lock();
	music_level = music;
	effects_level = effects;
	for (i = 0; i < OPL_VOICES; i++) if (voice[i].on) voice_level(i);
	plat_audio_unlock();
}

/* ------------------------------------------------------------------ */
/* Mixer                                                               */

static double tick_phase;

static void mix_waves(int32_t *acc, int frames)
{
	int v, i;
	for (v = 0; v < WAVE_VOICES; v++) {
		double g, gl, gr;
		int pan;
		if (!wvoice[v].on) continue;
		g = chan_gain(wvoice[v].seq, wvoice[v].chan, wvoice[v].vel) * 0.7 * (digital_master / 127.0);
		pan = wvoice[v].seq->ch[wvoice[v].chan].pan;
		gl = g * (pan <= 64 ? 1.0 : (127 - pan) / 63.0);
		gr = g * (pan >= 64 ? 1.0 : pan / 64.0);
		for (i = 0; i < frames; i++) {
			uint32_t k = (uint32_t)(wvoice[v].pos >> 32);
			double frac = (double)(uint32_t)wvoice[v].pos / 4294967296.0;
			int a, b;
			double x;
			if (k >= wvoice[v].len) { wvoice[v].on = 0; break; }
			if (wvoice[v].bits16) {
				const int16_t *d = (const int16_t *)wvoice[v].data;
				a = d[k]; b = k + 1 < wvoice[v].len ? d[k + 1] : a;
			} else {
				const uint8_t *d = wvoice[v].data;
				a = wvoice[v].sign ? (int8_t)d[k] : d[k] - 128;
				b = k + 1 < wvoice[v].len ? (wvoice[v].sign ? (int8_t)d[k + 1] : d[k + 1] - 128) : a;
				a <<= 8; b <<= 8;
			}
			x = a + (b - a) * frac;
			acc[i * 2] += (int32_t)(x * gl);
			acc[i * 2 + 1] += (int32_t)(x * gr);
			wvoice[v].pos += wvoice[v].step;
		}
	}
}

void AIL_port_render(int16_t *out, int frames)
{
	static int32_t acc[2 * 4096];
	int done = 0;
	while (done < frames) {
		int n = frames - done, i;
		double to_tick = (1.0 - tick_phase) * AIL_PORT_RATE / TICK_RATE;
		int16_t s[2];
		if (n > 4096) n = 4096;
		if (n > (int)to_tick + 1) n = (int)to_tick + 1;
		if (n < 1) n = 1;
		memset(acc, 0, sizeof(int32_t) * 2 * n);
		if (mdi_installed) {
			for (i = 0; i < n; i++) {
				OPL3_GenerateResampled(&opl, s);
				acc[i * 2] += s[0];
				acc[i * 2 + 1] += s[1];
			}
		}
		mix_waves(acc, n);
		for (i = 0; i < n * 2; i++) {
			int32_t x = acc[i];
			out[done * 2 + i] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
		}
		done += n;
		tick_phase += (double)n * TICK_RATE / AIL_PORT_RATE;
		while (tick_phase >= 1.0) {
			tick_phase -= 1.0;
			for (i = 0; i < MAX_SEQS; i++)
				if (seqs[i].used && seqs[i].status == SEQ_PLAYING) sequence_tick(&seqs[i]);
		}
	}
}

/* Master volumes, 0-127. XMIDI covers every sequence; digital scales the
   wave synth samples on top of that, as the DIG driver's mix did. */
void cdecl AIL_set_XMIDI_master_volume(HMDIDRIVER mdi, LONG vol)
{
	int i;
	(void)mdi;
	if (vol < 0) vol = 0;
	if (vol > 127) vol = 127;
	plat_audio_lock();
	xmidi_master = vol;
	for (i = 0; i < OPL_VOICES; i++) if (voice[i].on) voice_level(i);
	plat_audio_unlock();
}

void cdecl AIL_set_digital_master_volume(HDIGDRIVER dig, LONG vol)
{
	(void)dig;
	if (vol < 0) vol = 0;
	if (vol > 127) vol = 127;
	plat_audio_lock();
	digital_master = vol;
	plat_audio_unlock();
}

/* AIL DOS support: whole-file reads from the game folder */
void * cdecl FILE_read(char *name, void *dest)
{
	long size;
	void *p = plat_load_file(name, &size);
	if (!p || !dest) return p;
	memcpy(dest, p, size);
	free(p);
	return dest;
}

LONG cdecl FILE_size(char *name)
{
	long size;
	void *p = plat_load_file(name, &size);
	if (!p) return -1;
	free(p);
	return size;
}

LONG cdecl AIL_vmm_lock(void *p, ULONG size)
{
	(void)p; (void)size;
	return 1;
}
