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

typedef int32_t  S32;
typedef uint32_t U32;

typedef S32 HTIMER;
typedef struct ail_mdi    *HMDIDRIVER;
typedef struct ail_dig    *HDIGDRIVER;
typedef struct ail_seq    *HSEQUENCE;
typedef struct ail_synth  *HWAVESYNTH;

typedef void (cdecl *AILTIMERCB)(U32 user);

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
	S32  bank;
	S32  patch;
	S32  root_key;
	U32 file_offset;
	U32 size;
	S32  format;
	U32 flags;
	S32  playback_rate;
} WAVE_ENTRY;

void       cdecl AIL_startup(void);
void       cdecl AIL_shutdown(void);
S32       cdecl AIL_set_preference(U32 number, S32 value);

HTIMER     cdecl AIL_register_timer(AILTIMERCB fn);
U32      cdecl AIL_set_timer_user(HTIMER timer, U32 user);
void       cdecl AIL_set_timer_period(HTIMER timer, U32 microseconds);
void       cdecl AIL_set_timer_frequency(HTIMER timer, U32 hertz);
void       cdecl AIL_start_timer(HTIMER timer);
void       cdecl AIL_stop_timer(HTIMER timer);
void       cdecl AIL_release_timer_handle(HTIMER timer);
void       cdecl AIL_release_all_timers(void);

S32       cdecl AIL_install_MDI_INI(HMDIDRIVER *mdi);
S32       cdecl AIL_install_DIG_INI(HDIGDRIVER *dig);
void       cdecl AIL_uninstall_MDI_driver(HMDIDRIVER mdi);
void       cdecl AIL_uninstall_DIG_driver(HDIGDRIVER dig);

HSEQUENCE  cdecl AIL_allocate_sequence_handle(HMDIDRIVER mdi);
void       cdecl AIL_release_sequence_handle(HSEQUENCE seq);
S32       cdecl AIL_init_sequence(HSEQUENCE seq, void *start, S32 sequence_num);
void       cdecl AIL_start_sequence(HSEQUENCE seq);
void       cdecl AIL_stop_sequence(HSEQUENCE seq);
void       cdecl AIL_resume_sequence(HSEQUENCE seq);
void       cdecl AIL_end_sequence(HSEQUENCE seq);
void       cdecl AIL_set_sequence_volume(HSEQUENCE seq, S32 volume, S32 milliseconds);
void       cdecl AIL_set_sequence_loop_count(HSEQUENCE seq, S32 loop_count);
U32      cdecl AIL_sequence_status(HSEQUENCE seq);

HWAVESYNTH cdecl AIL_create_wave_synthesizer(HDIGDRIVER dig, HMDIDRIVER mdi, void *wave_lib, S32 polyphony);
void       cdecl AIL_destroy_wave_synthesizer(HWAVESYNTH ws);

void       cdecl AIL_set_XMIDI_master_volume(HMDIDRIVER mdi, S32 vol);
void       cdecl AIL_set_digital_master_volume(HDIGDRIVER dig, S32 vol);

/* AIL DOS support library */
void *     cdecl FILE_read(char *name, void *dest);    /* dest NULL = malloc'd */
S32       cdecl FILE_size(char *name);                /* -1 if missing */
S32       cdecl AIL_vmm_lock(void *p, U32 size);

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
