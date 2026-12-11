/*
 * The part of the Miles Audio Interface Library 3.03 API that Zoop uses,
 * rebuilt for the port.
 *
 * Music and sound effects are XMIDI sequences. Notes on channels whose
 * program is in the wave library (ZOOP.WVL) play its samples, like AIL's
 * wave synthesizer. Everything else plays on an emulated OPL3 (Nuked OPL3)
 * with the game's General MIDI timbres by The Fat Man (SAMPLE.OPL / SAMPLE.AD),
 * the way a Sound Blaster played it.
 *
 * The game calls these as it called AIL. The platform layer opens the audio
 * device and calls AIL_port_render() for sound, and AIL_port_service_timers()
 * from a timer thread.
 */
#ifndef ZOOP_AIL_H
#define ZOOP_AIL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef cdecl
#define cdecl
#endif

typedef int32_t  LONG;
typedef uint32_t ULONG;

typedef LONG HTIMER;
typedef struct ail_mdi    *HMDIDRIVER;
typedef struct ail_dig    *HDIGDRIVER;
typedef struct ail_seq    *HSEQUENCE;
typedef struct ail_synth  *HWAVESYNTH;

typedef void (cdecl *AILTIMERCB)(ULONG user);

#define AIL_INIT_SUCCESS  0
#define AIL_NO_INI_FILE   1
#define AIL_INIT_FAILURE  2

#define SEQ_FREE          0x0001
#define SEQ_DONE          0x0002
#define SEQ_PLAYING       0x0004
#define SEQ_STOPPED       0x0008

#define DIG_F_MONO_8      0
#define DIG_F_MONO_16     1
#define DIG_F_STEREO_8    2
#define DIG_F_STEREO_16   3
#define DIG_PCM_SIGN      0x0001

/* A wave library entry, as in ZOOP.WVL */
typedef struct {
	LONG  bank;
	LONG  patch;
	LONG  root_key;
	ULONG file_offset;
	ULONG size;
	LONG  format;
	ULONG flags;
	LONG  playback_rate;
} WAVE_ENTRY;

void       cdecl AIL_startup(void);
void       cdecl AIL_shutdown(void);
LONG       cdecl AIL_set_preference(ULONG number, LONG value);

HTIMER     cdecl AIL_register_timer(AILTIMERCB fn);
ULONG      cdecl AIL_set_timer_user(HTIMER timer, ULONG user);
void       cdecl AIL_set_timer_period(HTIMER timer, ULONG microseconds);
void       cdecl AIL_set_timer_frequency(HTIMER timer, ULONG hertz);
void       cdecl AIL_start_timer(HTIMER timer);
void       cdecl AIL_stop_timer(HTIMER timer);
void       cdecl AIL_release_timer_handle(HTIMER timer);
void       cdecl AIL_release_all_timers(void);

LONG       cdecl AIL_install_MDI_INI(HMDIDRIVER *mdi);
LONG       cdecl AIL_install_DIG_INI(HDIGDRIVER *dig);
void       cdecl AIL_uninstall_MDI_driver(HMDIDRIVER mdi);
void       cdecl AIL_uninstall_DIG_driver(HDIGDRIVER dig);

HSEQUENCE  cdecl AIL_allocate_sequence_handle(HMDIDRIVER mdi);
void       cdecl AIL_release_sequence_handle(HSEQUENCE seq);
LONG       cdecl AIL_init_sequence(HSEQUENCE seq, void *start, LONG sequence_num);
void       cdecl AIL_start_sequence(HSEQUENCE seq);
void       cdecl AIL_stop_sequence(HSEQUENCE seq);
void       cdecl AIL_resume_sequence(HSEQUENCE seq);
void       cdecl AIL_end_sequence(HSEQUENCE seq);
void       cdecl AIL_set_sequence_volume(HSEQUENCE seq, LONG volume, LONG milliseconds);
void       cdecl AIL_set_sequence_loop_count(HSEQUENCE seq, LONG loop_count);
ULONG      cdecl AIL_sequence_status(HSEQUENCE seq);

HWAVESYNTH cdecl AIL_create_wave_synthesizer(HDIGDRIVER dig, HMDIDRIVER mdi, void *wave_lib, LONG polyphony);
void       cdecl AIL_destroy_wave_synthesizer(HWAVESYNTH ws);

void       cdecl AIL_set_XMIDI_master_volume(HMDIDRIVER mdi, LONG vol);
void       cdecl AIL_set_digital_master_volume(HDIGDRIVER dig, LONG vol);

/* AIL DOS support library */
void *     cdecl FILE_read(char *name, void *dest);    /* dest NULL = malloc'd */
LONG       cdecl FILE_size(char *name);                /* -1 if missing */
LONG       cdecl AIL_vmm_lock(void *p, ULONG size);

/* --- for the platform layer --- */

/* Mixes `frames` stereo frames at AIL_PORT_RATE into out. Called with the audio lock held. */
#define AIL_PORT_RATE 44100
void AIL_port_render(int16_t *out, int frames);

/* Runs the timer callbacks that are due. now_us is a monotonic clock. */
void AIL_port_service_timers(uint64_t now_us);

/* Settings from the port's menu: 0-256, 256 is the original level. */
void AIL_port_set_levels(int music, int effects);

/* Provided by the platform layer */
void  plat_audio_lock(void);
void  plat_audio_unlock(void);
void *plat_load_file(const char *name, long *size);   /* from the game folder, NULL if missing; free() it */

#ifdef __cplusplus
}
#endif
#endif
