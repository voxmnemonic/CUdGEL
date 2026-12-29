/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * CUdGEL: FM industrial drum engine for the M-VAVE FM-1.
 * Portable C (no libc math): builds for the FM-1, the host test harness
 * and the WebAssembly preview. */
#ifndef VS_ENGINE_H
#define VS_ENGINE_H
#include <stdint.h>
#include <stddef.h>

/* On the FM-1 the render path and everything it touches must live in RAM:
 * the audio interrupt keeps running while Flash is being programmed. */
#if defined(__GCC_PI32V2__)
#include "fm1.h"
#define VS_AUDIO_CODE FM1_AUDIO_CODE
#define VS_AUDIO_DATA FM1_AUDIO_DATA
#endif
#ifndef VS_AUDIO_CODE
#define VS_AUDIO_CODE
#endif
#ifndef VS_AUDIO_DATA
#define VS_AUDIO_DATA
#endif

#define VS_SR          44100
#define VS_TRACKS      8
#define VS_MAX_STEPS   64
#define VS_PATTERNS    16
#define VS_METAL_T     2   /* PIPE and SLAB: struck metal, tuned resonators */
#define VS_METAL2_T    6
#define VS_IS_METAL(t) ((t) == VS_METAL_T || (t) == VS_METAL2_T)

/* ---- Per-track sound parameters (all stored as 0..127), 9 pages of 4 ----
 * Struck metal reads the first 12 its own way: TUNE RING BEND B.DEC,
 * SHAPE SPREAD DAMP RES, H.PITCH HAMMER H.DEC STRIKE. */
enum vs_param {
    /* BODY  */ VS_TUNE, VS_DECAY, VS_PAMT, VS_PDEC,
    /* SHAPE */ VS_HOLD, VS_SUB, VS_SNAP, VS_RES,
    /* FM    */ VS_RATIO, VS_INDEX, VS_FMDEC, VS_FDBK,
    /* NOISE */ VS_NOISE, VS_NZTYPE, VS_NZDEC, VS_NZTONE,
    /* HIT   */ VS_CLICK, VS_PUNCH, VS_ACCENT, VS_VARY,
    /* DIRT  */ VS_DRIVE, VS_DTYPE, VS_SHAPE, VS_BIAS,
    /* GRIT  */ VS_BITS, VS_RATE, VS_TONE, VS_MIX,
    /* SEND  */ VS_CHO, VS_DLY, VS_VRB, VS_DUCK,
    /* OUT   */ VS_LEVEL, VS_PAN, VS_CHOKE, VS_GATE,
    VS_NPARAM
};

/* ---- Master / FX parameters (0..127), 6 pages of 4 ---- */
enum vs_mparam {
    /* CHORUS */ VS_M_CHRATE, VS_M_CHDEPTH, VS_M_CHWIDTH, VS_M_CHRET,
    /* DELAY  */ VS_M_DLTIME, VS_M_DLFDBK, VS_M_DLTONE, VS_M_DLDIRT,
    /* REVERB */ VS_M_RVSIZE, VS_M_RVDAMP, VS_M_RVGATE, VS_M_RVRET,
    /* M.DIRT */ VS_M_DRIVE, VS_M_DTYPE, VS_M_SHAPE, VS_M_BIAS,
    /* OUTPUT */ VS_M_BITS, VS_M_TONE, VS_M_MIX, VS_M_OUT,
    /* GLOBAL */ VS_M_TEMPO, VS_M_SWING, VS_M_LENGTH, VS_M_PATTERN,
    VS_NMPARAM,
    /* SHATTER: kept apart in a save (vs_state.shatter) */ VS_M_SHSIZE = VS_NMPARAM, VS_M_SHCRUSH, VS_M_SHDROP, VS_M_SHFADE,
    VS_NMPARAM_ALL
};
#define VS_NFX VS_M_TEMPO            /* the ones before GLOBAL are part of each pattern's sound */

enum vs_dist { VS_D_SOFT, VS_D_HARD, VS_D_FOLD, VS_D_RECT, VS_D_FUZZ, VS_D_RASP, VS_NDIST };
enum vs_noise { VS_N_WHITE, VS_N_METAL, VS_N_RING, VS_NNOISE };
#define VS_TEETH_T 7      /* STMP: the track with TEETH... */
#define VS_TEETH   126    /* ...at this NZ.TYPE. Not 127: saves from before v1.3.0 hold that for RING */

/* Step flags */
#define VS_STEP_ON      0x01u
#define VS_STEP_ACCENT  0x02u
#define VS_STEP_RATCHET 0x0cu   /* (flags>>2)&3 -> 1..4 hits */
#define VS_STEP_NOTE    0xf0u   /* flags>>4: scale degree 0..15 above TUNE (minor) */

/* A parameter lock: one sound parameter of one track, set for one step.
 * step 0xff = unused. Each pattern has a pool of VS_LOCKS. */
#define VS_LOCKS 16
struct vs_lock { uint8_t step, track, param, value; };

/* Song: a list of patterns, each played for a number of 16-step bars. */
#define VS_SONG_LEN 64
struct vs_song_step { uint8_t pattern, bars; };   /* pattern 0..15, bars 1..64 */

struct vs_pattern {
    uint8_t steps[VS_TRACKS][VS_MAX_STEPS];
    uint8_t length[VS_TRACKS];     /* 1..64 */
};

/* Everything that makes a pattern's sound: the eight tracks, the effects, the
 * LFOs and which tracks reach the FX. Starts laid out as struct vs_state does. */
struct vs_kit {
    uint8_t param[VS_TRACKS][VS_NPARAM], fx[VS_NFX];
    uint8_t lfo[VS_TRACKS][2][4], fx_on;
};

/* Persistent state: everything a save writes. param, mparam, lfo and fx_on are
 * the sound in use, the current pattern's; its own kit is only brought up to
 * date when another pattern takes over. */
struct vs_state {
    uint8_t param[VS_TRACKS][VS_NPARAM];
    uint8_t mparam[VS_NMPARAM];
    uint8_t mute;                  /* bit per track */
    uint8_t current;               /* pattern index */
    struct vs_pattern pattern[VS_PATTERNS];
    char name[12];                 /* project name, A-Z 0-9 space - # (no terminator) */
    uint8_t slot;                  /* project slot it was last saved to/loaded from, 0xff none */
    uint8_t bass[VS_TRACKS];       /* unused: was a low-end boost (added in v5) */
    uint8_t fx_on;                 /* bit per track: its sends reach the FX (added in v6) */
    struct vs_lock lock[VS_PATTERNS][VS_LOCKS];   /* parameter locks (added in v7) */
    struct vs_song_step song[VS_SONG_LEN];        /* song (added in v8: keep last) */
    uint8_t song_len, song_on, song_stop;          /* entries; song mode; stop at the end (else loop) */
    uint8_t lfo[VS_TRACKS][2][4];  /* two LFOs a track: DEST (0 off, else a parameter + 1), RATE, DEPTH (64 = 0), SHAPE (v11) */
    uint8_t punch[VS_PATTERNS][6];      /* punch-in lane (v12): SWARM, RELAPSE, RUPTURE; [row*2 + s/8] bit s%8 = step s of each bar */
    struct vs_kit kit[VS_PATTERNS];     /* every pattern's sound (v13) */
    uint8_t shatter[VS_PATTERNS][4];    /* SHATTER, each pattern's: SIZE, CRUSH, DROP, FADE (v14) */
};
/* Older saves are this struct cut short: v13 has no SHATTER, v12 has one sound for every pattern, v11 has no punch-in lane, v8-v10 no LFOs, v7 no song, v6 no locks, v5 no fx_on, v4 no bass[]. */
#define VS_STATE_V13_BYTES offsetof(struct vs_state, shatter)
#define VS_STATE_V12_BYTES offsetof(struct vs_state, kit)
#define VS_STATE_V11_BYTES (VS_STATE_V12_BYTES - VS_PATTERNS * 6)
#define VS_STATE_V10_BYTES (VS_STATE_V11_BYTES - VS_TRACKS * 8)
#define VS_STATE_V7_BYTES (VS_STATE_V10_BYTES - sizeof(struct vs_song_step) * VS_SONG_LEN - 3)
#define VS_STATE_V6_BYTES (VS_STATE_V7_BYTES - sizeof(struct vs_lock) * VS_PATTERNS * VS_LOCKS)
#define VS_STATE_V5_BYTES (VS_STATE_V6_BYTES - 1)
#define VS_STATE_V4_BYTES (VS_STATE_V5_BYTES - VS_TRACKS)
#define VS_SLOTS 16
#define VS_NAME_LEN 12

/* Performance macros, held from the panel. */
enum { VS_PERF_FILL = 1, VS_PERF_STUTTER = 2, VS_PERF_BLAST = 4, VS_PERF_GLITCH = 8, VS_PERF_POSSESS = 16 };

/* --- Lifecycle --- */
void vs_engine_init(void);                         /* and the first stock project */
struct vs_state *vs_state(void);
/* The projects it ships with, first in the list of projects. IKLwA has its halves
 * of the first two, also first. */
#define VS_STOCKS 3
#define VS_IRON 2
void vs_engine_load_stock(unsigned i);             /* then vs_engine_apply_all */
const char *vs_stock_name(unsigned i);             /* VS_NAME_LEN characters */
void vs_engine_apply_all(void);                    /* after loading a state */

/* --- Control-context edits (UI / MIDI task) --- */
void vs_param_set(unsigned track, unsigned p, int value);
void vs_fx_route(unsigned track, int on);       /* the track's sends reach the FX or not */
/* Parameter locks (control context). get: the value or -1. set: 0, or -1 when the
 * pattern's pool is full. clear: step 0xff = every step; returns how many went. */
int vs_lock_get(unsigned pattern, unsigned step, unsigned track, unsigned param);
int vs_lock_set(unsigned pattern, unsigned step, unsigned track, unsigned param, int value);
unsigned vs_lock_clear(unsigned pattern, unsigned step, unsigned track);
unsigned vs_lock_count(unsigned pattern);
/* Call often from the control loop: readies the sound for the next locked steps. */
void vs_locks_prepare(void);
/* Song mode: PLAY starts at entry `from`; status gives the entry and bar playing
 * (entry 0xff when the song is not running). */
void vs_song_from(unsigned entry);
void vs_song_status(unsigned *entry, unsigned *bar);
void vs_value_format(unsigned track, unsigned p, int value, char out[8]);
void vs_mparam_set(unsigned p, int value);
int vs_mparam_get(unsigned p);                     /* SHATTER's included */
void vs_trigger(unsigned track, unsigned velocity);   /* panel task, queued, 1..127 */
void vs_trigger_midi(unsigned track, unsigned velocity); /* MIDI task, separate queue */
void vs_trigger_note(unsigned track, unsigned velocity, unsigned note);  /* panel task, note 0..15 */
void vs_shatter(unsigned track_mask);  /* tracks held: their next step is caught and broken up until they let go */
void vs_note_name(unsigned track, unsigned note, char out[5]);   /* e.g. "F#3" for a step note */
void vs_transport(int run);                        /* 1 start, 0 stop */
void vs_clock_step(void);                          /* MIDI task: every 6th MIDI clock after Start */
int  vs_running(void);
void vs_perf(unsigned mask);
unsigned vs_lane_now(void);   /* the punch-in lane: bits 0-2 firing (as VS_PERF_*), 4-7 its step; 0 when stopped */
void vs_pattern_select(unsigned index);            /* queued to bar end if running */
unsigned vs_pattern_pending(void);                 /* 0xff when none */
void vs_pattern_copy(unsigned to);                 /* the current one, its locks, moves and sound */
unsigned vs_pattern_live(void);                    /* whose sound the state holds: the current one, a moment later */
void vs_record_hit(unsigned track, unsigned accent); /* quantized live record */
void vs_record_note(unsigned track, unsigned accent, unsigned note);   /* with its note */

/* --- Read-back for the UI --- */
unsigned vs_track_position(unsigned track);        /* current step index */
unsigned vs_track_activity(unsigned track);        /* 0..255 envelope for meters */
unsigned vs_track_hits(unsigned track);            /* counts triggers (wraps at 256): a change = a new hit */
unsigned vs_output_peak(void);                     /* 0..255 */
unsigned vs_delay_view(unsigned ch, unsigned back);   /* the loudest of the 18 delay-line samples that end `back` samples ago: 0..127, square law */
unsigned vs_reverb_view(void);                     /* what rings in the reverb, after GATE and RETURN: 0..255 */

/* --- The link: what a second FM-1 on the USB port needs to play along ---
 * While it is on, vs_render queues USB-MIDI event packets: MIDI clock, Start
 * and Stop, and on channel 10 the pattern (Program Change), every hit (notes
 * 36..43), the performance moves (CC 102..105) and whose line it is when the
 * two characters talk (CC 106, from vs_link_cue). peek copies up to max
 * packets without taking them; done takes n. MIDI that comes in is not sent on. */
void vs_link(int on);                                  /* control context; empties the queue */
void vs_link_cue(unsigned v);                          /* control context; 0..127, goes out with the next block */
VS_AUDIO_CODE unsigned vs_link_peek(uint32_t *out, unsigned max);
VS_AUDIO_CODE void vs_link_done(unsigned n);

/* --- Audio context --- */
VS_AUDIO_CODE void vs_render(int32_t *out_q23, unsigned frames); /* interleaved L/R */

/* --- Text helpers for the UI --- */
const char *vs_param_name(unsigned p);
/* The name of a sound page that is struck metal's own, or 0: the drums' name fits */
const char *vs_sound_page(unsigned track, unsigned page);
const char *vs_param_label(unsigned track, unsigned p);
void vs_state_migrate(struct vs_state *s, unsigned version);   /* a save older than v14 */
void vs_engine_new_project(void);   /* a tame kit (no FX sends, no dirt), every pattern empty, no song */
/* LFOs: the panel task calls vs_lfo_tick often; it moves each track's sound
 * around its settings without touching them, and swaps the sound when the
 * pattern changes. */
void vs_lfo_tick(uint32_t now_ms);
int vs_lfo_value(unsigned t, unsigned i);          /* -256..256, the LFO's output now */
const char *vs_lfo_rate_name(unsigned r);          /* r < VS_LFO_RATES */
const char *vs_lfo_shape_name(unsigned s);         /* s < VS_LFO_SHAPES */
#define VS_LFO_RATES 8
#define VS_LFO_SHAPES 5
unsigned vs_scale_step(int d);
unsigned vs_key_step(int d);                     /* the key: 0-11 = C-B, 12 = each track's TUNE */
void vs_octave(unsigned track, int d);           /* TUNE an octave up (d > 0) or down */                   /* the step notes' scale: move it, and/or read it */
const char *vs_scale_name(unsigned scale);
const char *vs_mparam_name(unsigned p);
void vs_param_format(unsigned track, unsigned p, char out[8]);
void vs_mparam_format(unsigned p, char out[8]);
const char *vs_track_name(unsigned track);
/* Transfer curve of a dirt stage for display (-1 = master). The audio side
 * computes it, so the panel task needs no floating point. read returns the
 * type; out[] holds 64 points, -120..120 (100 = full scale). */
void vs_curve_request(int track);
unsigned vs_curve_read(int8_t out[64]);
/* Raised around Flash erase/write: the audio side then skips non-RAM setup. */
void vs_flash_busy(int busy);

/* --- Persistence helpers --- */
uint32_t vs_crc32(const void *data, size_t bytes);
int vs_state_valid(const struct vs_state *s);

#endif
