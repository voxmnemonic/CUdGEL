/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * CUdGEL: FM industrial drum engine.
 * Copyright (c) 2026 CUdGEL contributors.
 *
 * Fixed-point throughout: the FM-1's audio interrupt must not touch the FPU
 * (the stock DSP is integer-only, and float there hangs the device), so no
 * float or double appears anywhere in this file. Conventions:
 *   signals Q24 (1.0 = 1 << 24), envelopes/decays Q30, gains Q24 or Q16,
 *   phases uint32 (one turn = 2^32). Mapping tables: tools/gen_tables.py. */
#include "vs_engine.h"
#include "vs_tables.h"
/* Two tracks, PIPE and SLAB, are struck metal: the drum voice (a short sine
 * thump, noise, CLICK) is only the hammer, and what it hits is a bank of four
 * tuned comb filters (res_run). They reuse the slots of the drum parameters a
 * hammer has no need of, so saves and locks keep their layout. */

#define VS_INLINE static inline __attribute__((always_inline))
/* One shared copy in RAM instead of an inlined copy at every call site:
 * keeps the image inside the FM-1's flash layout. */
#define VS_SHARED static VS_AUDIO_CODE __attribute__((noinline))
/* Control-only code (never runs in the audio interrupt): built for size.
 * clang's minsize is -Oz for one function; the audio path stays at -O2. */
#if defined(__clang__)
#define VS_CTRL __attribute__((minsize))
#else
#define VS_CTRL
#endif
/* Audio-context code that runs rarely (once per step or per hit, or on STOP):
 * kept in RAM like the rest of the audio path, but built for size. */
#define VS_RARE VS_SHARED VS_CTRL
#if defined(__clang__)
#define VS_NO_UNROLL _Pragma("clang loop unroll(disable)")
#else
#define VS_NO_UNROLL
#endif

#define Q24 (1 << 24)
#define Q30 (1 << 30)
/* a * b >> s, both operands 32-bit (every caller's operands fit int32).
 * The empty asm makes each operand a fresh 32-bit value where the multiply
 * happens. Without it JieLi's compiler (LLVM 4) hoists a loop-invariant
 * operand out of the loop already widened to 64 bits, and then multiplies
 * 64 x 64 (four multiplies and three adds) instead of 32 x 32 (one). */
#define VS_REG(x) __asm__("" : "+r"(x))
static inline __attribute__((always_inline)) int32_t mulq(int32_t a, int32_t b, unsigned s)
{
    VS_REG(a); VS_REG(b);
    return (int32_t)(((int64_t)a * b) >> s);
}
#define MULQ(a, b, s) mulq((int32_t)(a), (int32_t)(b), (s))
/* Copies whole words, from RAM: the barrier stops the compiler from turning the
 * loop into memcpy(), whose code is in flash. 0: they were the same already. */
VS_INLINE int32_t copy32(void *to, const void *from, unsigned bytes)
{
    int32_t *d = (int32_t *)to, x = 0; const int32_t *a = (const int32_t *)from;
    for (unsigned i = 0; i < bytes / 4u; ++i) { x |= d[i] ^ a[i]; d[i] = a[i]; __asm__ volatile("" ::: "memory"); }
    return x;
}
#define K_Q24(x) ((int32_t)((x) * 16777216.0 + 0.5))     /* constant folding only */
#define K_Q30(x) ((int32_t)((x) * 1073741824.0 + 0.5))

/* ------------------------------------------------------------------ */
/* Integer waveshapes                                                  */
/* ------------------------------------------------------------------ */
/* The sine turn (1024 steps and the first again), the soft-clip and the
 * square-root curves: worked out at boot into RAM, in integers, giving
 * exactly the values tools/gen_tables.py checks. RAM is cheaper than flash
 * here (2.5 KB less flash), and the audio code needs no quadrant logic. */
static int16_t tab_sin_q15[1025];
static int32_t tab_soft_q24[258];   /* soft(x), x in [0, 4], 256 steps (+1 guard) */
static int32_t tab_sqrt_q24[258];   /* sqrt(x), x in [0, 1], 256 steps (+1 guard) */
VS_CTRL static void sin_unfold(void)
{
    int64_t c = 1 << 30, sn = 0;               /* a turn of 1024 steps, rotated in Q30 */
    for (unsigned i = 0; i <= 256u; ++i) {
        int16_t v = (int16_t)((sn * 32767 + (1 << 29)) >> 30);
        int64_t c1 = (c * 1073721611 - sn * 6588356 + (1 << 29)) >> 30;
        sn = (sn * 1073721611 + c * 6588356 + (1 << 29)) >> 30; c = c1;
        tab_sin_q15[i] = v; tab_sin_q15[512u - i] = v;
        tab_sin_q15[512u + i] = (int16_t)-v; tab_sin_q15[(1024u - i)] = (int16_t)-v;
    }
    for (uint32_t i = 0; i < 258u; ++i) {
        /* soft(x) = x (27 + x^2) / (27 + 9 x^2), x = i / 64, rounded; 1 from x = 3 */
        uint64_t den = 110592u + 9u * i * i, num = ((uint64_t)(i * (110592u + i * i)) << 19) + den;
        tab_soft_q24[i] = i >= 192u ? Q24 : (int32_t)(num / (2u * den));
        /* round(sqrt(i << 40)): Newton from above, then round to nearest */
        uint64_t n = (uint64_t)i << 40, x = 1u << 25, y;
        while (n && (y = (x + n / x) >> 1) < x) x = y;
        if (!n) x = 0;
        tab_sqrt_q24[i] = (int32_t)(x + (n - x * x > x));
    }
}
/* sin, Q24: 1024 steps per turn, linear interpolation between them */
VS_INLINE int32_t lut_sin(uint32_t phase)             /* Q24 */
{
    uint32_t i = phase >> 22, f = (phase >> 6) & 0xffffu;
    int32_t a = tab_sin_q15[i], b = tab_sin_q15[i + 1u];
    return (a + (((b - a) * (int32_t)f) >> 16)) * 512;
}
VS_INLINE int32_t iabs(int32_t x) { return x < 0 ? -x : x; }
VS_INLINE int32_t clampi32(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : (x > hi ? hi : x); }
/* Shift toward zero. A plain >> rounds toward minus infinity, so in a
 * feedback loop the smallest negative values never decay: the reverb kept
 * ringing at about -44 dB forever. Rounding toward zero always loses energy. */
VS_INLINE int32_t shr_tz(int32_t x, unsigned s) { return x < 0 ? -((-x) >> s) : x >> s; }
VS_INLINE int32_t soft_i(int32_t x)                   /* tanh-like, Q24 in/out */
{
    int32_t a = iabs(x);
    int32_t y;
    if (a >= (4 << 24)) y = tab_soft_q24[256];
    else {
        uint32_t i = (uint32_t)a >> 18; int32_t f = (int32_t)((uint32_t)a & 0x3ffffu);
        int32_t p = tab_soft_q24[i], q = tab_soft_q24[i + 1];
        y = p + MULQ(q - p, f, 18);
    }
    return x < 0 ? -y : y;
}
VS_SHARED int32_t soft(int32_t x) { return soft_i(x); }
VS_INLINE int32_t root(int32_t a)                     /* sqrt on 0..1, Q24 */
{
    if (a <= 0) return 0;
    if (a >= Q24) return Q24;
    uint32_t i = (uint32_t)a >> 16; int32_t f = (int32_t)((uint32_t)a & 0xffffu);
    int32_t p = tab_sqrt_q24[i], q = tab_sqrt_q24[i + 1];
    return p + MULQ(q - p, f, 16);
}

/* ------------------------------------------------------------------ */
/* Names                                                               */
/* ------------------------------------------------------------------ */
static const char *const ratio_text[16] = {
    "0.25", "0.5", "1.0", "1.41", "1.5", "2.0", "2.37", "2.76",
    "3.0", "3.5", "4.2", "5.19", "6.13", "7.0", "9.6", "11.3"
};
static const char *const dist_text[VS_NDIST] = { "SOFT", "HARD", "FOLD", "RECT", "FUZZ", "RASP" };
static const char *const noise_text[VS_NNOISE] = { "WHITE", "METAL", "RING" };
/* Six square oscillators at classic metal-percussion ratios (Q16, re 400 Hz). */
static const uint32_t metal_q16[6] = { 33620, 49873, 60555, 85656, 88474, 131072 };
/* Delay divisions in 16th notes x12 (so triplets stay integral). */
static const uint16_t div_x12[12] = { 6, 8, 12, 16, 18, 24, 32, 36, 48, 64, 72, 96 };
static const char *const div_text[12] = {
    "1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2"
};
static const char *const track_names[VS_TRACKS] = {
    "KICK", "SNAR", "PIPE", "HATC", "HATO", "TOM", "SLAB", "STMP"
};
static const char *const param_names[VS_NPARAM] = {
    "TUNE", "DECAY", "P.AMT", "P.DEC",
    "HOLD", "SUB", "SNAP", "RES",
    "RATIO", "INDEX", "FM.DEC", "FDBK",
    "NOISE", "NZ.TYPE", "NZ.DEC", "NZ.TONE",
    "CLICK", "PUNCH", "ACCENT", "VARY",
    "DRIVE", "TYPE", "SHAPE", "BIAS",
    "BITS", "RATE", "TONE", "MIX",
    "CHORUS", "DELAY", "REVERB", "DUCK",
    "LEVEL", "PAN", "CHOKE", "GATE"
};
static const char *const mparam_names[VS_NMPARAM_ALL] = {
    "RATE", "DEPTH", "WIDTH", "RETURN",
    "TIME", "FDBK", "TONE", "DIRT",
    "SIZE", "DAMP", "GATE", "RETURN",
    "DRIVE", "TYPE", "SHAPE", "BIAS",
    "BITS", "TONE", "MIX", "OUT",
    "TEMPO", "SWING", "LENGTH", "PATTERN",
    "SIZE", "CRUSH", "DROP", "FADE"
};


/* ------------------------------------------------------------------ */
/* State                                                               */
/* ------------------------------------------------------------------ */
/* One dirt stage: drive -> shaper(type, shape) with bias -> wet/dry -> bits/rate. */
struct vs_dirt {
    int32_t drive_q16, bias, bias_off, shape, mix;   /* Q24 except drive */
    int32_t dz_t, dz_inv, fold_mul;                   /* shape-derived, Q24 */
    int type, shift, hold;                            /* shift: bit-crush step, 0 = off */
};

/* Derived per-track coefficients (integer, computed in the panel task). */
struct vs_coef {
    uint32_t freq_inc, pamt_q16, pmul, amul, fmmul, nzmul, nz_a;   /* decays/filters Q30 */
    uint32_t pmulN, amulN, fmmulN, nzmulN;                     /* the decays over a run (SEG samples) */
    uint32_t ratio_q16, metal_inc[6];
    int32_t click, punch, vary, accent, sub, snap;                 /* Q24 */
    int32_t index, fdbk;                                           /* Q24 turns */
    int32_t noise;                                                 /* Q24 */
    int nz_hp, nz_type, hold, gate, choke, teeth;
    int32_t svf_a1, svf_a2, svf_a3;                                /* Q28 */
    struct vs_dirt d;
    int32_t cho, dly, vrb, duck, level, pan_l, pan_r;              /* Q24 */
    int32_t rumble, low;                                           /* KICK's lane, Q24 */
    int res;                                                       /* struck metal */
    uint32_t rlen[4], ring_mul;                                    /* its combs: half periods (samples, Q12), decay per sample Q30 */
    int32_t rcomp, rdamp, strike, hammer;                          /* the damping's own delay Q12; Q24, Q24, Q30 */
    uint32_t key_mul;                                              /* Q16: down to the project's key */
};

struct vs_voice {
    uint32_t car, mod, sub_ph, metal[6];
    int32_t amp, penv, mod_env, nz_env, fade;                      /* Q30 */
    int32_t click;                                                 /* Q24 level, decays */
    int32_t fb1, fb2, nz_lp, dc_x, dc_y, ic1, ic2, crush_v;  /* Q24 */
    int32_t gain;                                                  /* Q24 */
    uint32_t drive_boost, pitch_mul;                               /* Q16 */
    int crush_n, gate_left, hold_left;
    int ratchet_left, ratchet_every, ratchet_count, ratchet_vel, note, teeth;   /* teeth: this hit is TEETH */
    const struct vs_coef *vc;                                      /* the sound this hit plays with */
    uint32_t rng;                                                  /* its own white-noise generator */
    int ring; int32_t ring_pk;                                     /* struck metal: samples until it counts as silent; its level Q24 */
};

static struct vs_state st;
static struct vs_coef coef[VS_TRACKS];
/* Parameter locks: the control loop computes the sound of the next locked
 * steps into a few shared buffers ahead of time; the step that matches plays
 * with it. Nothing is computed in the audio interrupt. */
#define LOCK_BUFS 4
static struct vs_coef lock_coef[LOCK_BUFS];
static volatile uint32_t lock_tick[VS_TRACKS];
static volatile int8_t lock_buf[VS_TRACKS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static volatile uint8_t lock_pat[VS_TRACKS];
/* A locked hit plays from its track's own copy: it may ring on long after its
 * buffer has gone to another track's step. */
static struct vs_coef held_coef[VS_TRACKS];
static const struct vs_coef *next_coef;               /* audio side: set just before voice_trigger */
static struct vs_voice voice[VS_TRACKS];

/* Master derived values */
static struct vs_master {
    uint32_t ch_rate, ch_width; int32_t ch_depth_q16, ch_ret;
    uint32_t dl_target_q16, dl_tone; int32_t dl_fdbk, dl_dirt_q16, dl_dirt_inv;
    int32_t rv_fb, rv_damp, rv_ret; int rv_gate_hold;
    struct vs_dirt d; uint32_t tone; int32_t out;
    uint32_t step_q8; int32_t swing_q16;
} m;

/* Every pattern has its own sound. The control loop works out the next one
 * ahead of time, like the locks, and the audio side takes it whole on the step
 * where the pattern changes. The control loop then moves the settings: the old
 * ones into their pattern's kit, the new ones out of theirs. */
static struct vs_coef next_coefs[VS_TRACKS]; static struct vs_master next_m;
_Static_assert(sizeof coef % 4u == 0 && sizeof m % 4u == 0, "copy32 takes whole words");
static volatile uint8_t kit_ready = 0xff;             /* the pattern those two are for; 0xff: none yet */
static volatile uint8_t kit_now;                      /* the pattern whose sound plays */
static uint8_t kit_live;                              /* control loop: the pattern whose settings st holds */

/* Event rings: one per producer (panel task, MIDI task). */
struct vs_ring { volatile uint8_t head, tail; uint8_t track[64], vel[64]; };
static struct vs_ring ring_ui, ring_midi;
static volatile int run_request = -1;
static volatile unsigned perf_mask;
static volatile uint8_t pattern_pending = 0xff;
static volatile uint8_t song_pos, song_bar, song_from;   /* song: entry playing, bars into it, PLAY start */
static volatile uint8_t flash_busy;
static volatile int8_t curve_target = -2;

/* Sequencer state (audio context) */
static int running;
static uint32_t tick;                 /* 16th-note counter since start */
static int countdown;                 /* samples to next tick */
static int current_step_len = 5000;
static uint32_t stutter_tick; static int stutter_on;
/* POSSESSED: a window of the pattern looped, crawling forward a step on each
 * pass, its size breathing (4, 2, 1 ...), now and then played backwards */
static uint32_t poss_base; static uint8_t poss_on, poss_i, poss_pass, poss_rev;
static const uint8_t poss_w[8] = { 4, 4, 2, 4, 3, 2, 1, 1 };
static volatile uint8_t pos_view[VS_TRACKS];
static volatile uint32_t skip_tick[VS_TRACKS];
static volatile uint8_t skip_valid[VS_TRACKS];

/* FX buffers */
#define CHO_SIZE 512u           /* longest tap is 220 + 265 samples */
/* The delay runs at 1/8 rate (5.5 kHz): 0.74 s in 8 KB. Its repeats are
 * darker and grittier, and the SDK keeps the free RAM it needs. */
#define DLY_DECIM 8u
#define DLY_SIZE 4096u
#define DLY_SPAN (DLY_SIZE * DLY_DECIM)       /* in full-rate samples */
static int16_t cho_buf[CHO_SIZE];       /* Q14 */ static unsigned cho_w; static uint32_t cho_lfo;
/* Delay lines hold companded 8-bit samples (square law): 0.74 s in 64 KB. */
static int8_t dly_l[DLY_SIZE], dly_r[DLY_SIZE]; static unsigned dly_w, dly_phase;
static int32_t dly_acc_l, dly_acc_r;
static uint32_t dly_cur = 11025u << 16; static int32_t dly_lp_l, dly_lp_r;

/* The reverb runs at half the sample rate (22.05 kHz): its tail is dark
 * anyway, and it costs half the time and half the memory. */
static const uint16_t comb_len[4] VS_AUDIO_DATA = { 558, 594, 639, 678 };
static const uint16_t ap_len[2] VS_AUDIO_DATA = { 278, 221 };
#define SPREAD 12
/* The lines end to end, left then right, each as long as it needs to be */
static int16_t comb_buf[2 * (558 + 594 + 639 + 678) + 4 * SPREAD];    /* Q13 */
static int16_t ap_buf[2 * (278 + 221) + 2 * SPREAD];
static unsigned comb_i[2][4], ap_i[2][2];
static int32_t comb_lp[2][4];
static int rv_phase;                             /* 1: half of an input pair is held */
static int32_t rv_held, rv_yl, rv_yr, rv_pl, rv_pr;   /* held input; last two outputs */
static int32_t gate_env, gate_gain; static int gate_timer;

/* Struck metal: four comb lines for each of its tracks. The feedback is
 * inverted, so a line half a period long rings at the odd harmonics: half the
 * memory, and no DC to pile up. 640 samples reach down to 34.5 Hz (C#1). The
 * upper two are never as long: at most 1/1.6 and 1/2.3 of the first
 * (metal_ratio, SPREAD). End to end, like the reverb's. */
#define RES_N 640
static const uint16_t res_n[4] VS_AUDIO_DATA = { RES_N, RES_N, 400, 280 };
static int16_t res_buf[2][RES_N + RES_N + 400 + 280];   /* Q13 */
static int32_t res_lp[2][4], res_len[2][4];      /* damping state Q24; lengths now, Q12 */
static int res_w[2][4];

/* SHATTER: the held tracks' next step is caught in 4 KB (half rate, the
 * delay's 8-bit code) and then played over and over in their place. */
#define SHAT_N 4096u
static int8_t shat_buf[SHAT_N];
static volatile uint8_t shat_req;                /* tracks held on the panel */
static uint8_t shat_on, step_hits;               /* tracks caught; tracks the last step played */
static unsigned shat_n, shat_w, shat_slice, shat_t, shat_rd, shat_rate;   /* steps since; samples caught; Q16 but for the first three */
static int shat_odd, shat_hold, shat_shift, shat_hn, shat_count;
static int32_t shat_held, shat_v, shat_gain;
static int32_t shat_in[32];

static int32_t bus_kick[32], b_low[32], lane_env, lane_low;
/* RUMBLE: three combs at 1/16 rate (2.8 kHz), dark and driven, under the kick */
static const uint16_t rum_n[3] VS_AUDIO_DATA = { 124, 167, 229 };
static int16_t rum_buf[124 + 167 + 229];
static unsigned rum_i[3], rum_ph; static int32_t rum_acc, rum_in, rum_lp, rum_y, rum_p;
static int32_t duck_env;                         /* Q30 */
/* Idle tracking: effects and the master bus are skipped once their input is
 * silent and their tails have died away, so a quiet machine costs ~nothing. */
#define QUIET (Q24 >> 14)                         /* about -84 dB */
static int fx_cho_left, fx_dly_left, fx_rv_left, master_left;
static int32_t stop_gain = Q30; static int stop_fading;
static int32_t master_lp_l, master_lp_r, mdc_xl, mdc_yl, mdc_xr, mdc_yr;
static uint32_t noise_state = 0x13572468u;

static volatile uint8_t activity[VS_TRACKS];
static volatile uint8_t hit_count[VS_TRACKS];   /* +1 per trigger: the UI flashes on a change */
static volatile uint8_t peak_view; static int32_t peak_hold;

/* ------------------------------------------------------------------ */
/* Dirt                                                                */
/* ------------------------------------------------------------------ */
VS_INLINE int32_t deadzone(int32_t x, int32_t t, int32_t inv)
{
    int32_t a = iabs(x);
    if (a <= t) return 0;
    a = MULQ(a - t, inv, 24);
    return x < 0 ? -a : a;
}
/* x already driven and biased (Q24, |x| <= 30); SHAPE per type:
 *   SOFT knee (round -> brick)   HARD crossover dead zone
 *   FOLD number of folds         RECT half-wave -> full-wave
 *   FUZZ sputter gate            RASP square root -> fourth root
 * if-chain rather than switch: no jump table in Flash-resident rodata. */
VS_CTRL static __attribute__((noinline)) int32_t shaper(int32_t x, const struct vs_dirt *d)   /* control side: curves, bias offset */
{
    int type = d->type; int32_t s = d->shape;
    if (type == VS_D_SOFT) {
        int32_t a = soft(x);
        return s ? a + MULQ(clampi32(x, -Q24, Q24) - a, s, 24) : a;   /* SHAPE 0: plain soft clip */
    }
    if (type == VS_D_HARD) return clampi32(deadzone(x, d->dz_t, d->dz_inv), -Q24, Q24);
    if (type == VS_D_FOLD) {
        int32_t u = MULQ(x, d->fold_mul, 24) + Q24;     /* (x * folds + 1) */
        int32_t y = (u >> 2) & (Q24 - 1);                /* fractional part of u / 4 */
        return y < (Q24 >> 1) ? 4 * y - Q24 : 3 * Q24 - 4 * y;
    }
    if (type == VS_D_RECT) {
        int32_t h = x > 0 ? x : 0;
        return soft(2 * (s ? h + MULQ(iabs(x) - h, s, 24) : h));
    }
    if (type == VS_D_FUZZ) {
        int32_t y = deadzone(x, d->dz_t, d->dz_inv);
        y = y > 0 ? MULQ(y, K_Q24(2.5), 24) : MULQ(y, K_Q24(0.6), 24);
        return clampi32(MULQ(soft(y), K_Q24(1.3), 24), -K_Q24(0.7), Q24);
    }
    int32_t a = iabs(x); if (a > Q24) a = Q24;
    int32_t r = root(a);
    if (s) r = r + MULQ(root(r) - r, s, 24);
    return x < 0 ? -r : r;
}
VS_INLINE int32_t dirt_static(const struct vs_dirt *d, int32_t x, uint32_t boost_q16)
{
    int64_t g = ((int64_t)d->drive_q16 * boost_q16) >> 16;
    int64_t driven = ((int64_t)x * g) >> 16;
    if (driven > (30 << 24)) driven = 30 << 24;
    if (driven < -(30 << 24)) driven = -(30 << 24);
    int32_t wet = shaper((int32_t)driven + d->bias, d) - d->bias_off;
    return x + MULQ(wet - x, d->mix, 24);
}
/* A dirt stage over a run of samples, in place: the same math as dirt_static
 * per sample, with the TYPE chosen once for the run instead of per sample,
 * and no function call per sample. */
#define DIRT_LOOP(SHAPE) \
    for (unsigned k = 0; k < n; ++k) { \
        int32_t x = buf[k]; \
        int32_t u = MULQ(clampi32(x, -xmax, xmax), dgain, 16) + bias, wet; \
        SHAPE; \
        wet -= bias_off; \
        buf[k] = mix == Q24 ? wet : x + MULQ(wet - x, mix, 24); \
    }
VS_SHARED void dirt_run(const struct vs_dirt *d, int32_t *buf, unsigned n, int32_t dgain)
{
    const int32_t bias = d->bias, bias_off = d->bias_off, mix = d->mix, s = d->shape;
    const int32_t dz_t = d->dz_t, dz_inv = d->dz_inv, fold_mul = d->fold_mul;
    /* the drive stops at 30.0: clamping the input instead keeps it in 32 bits */
    /* (30 << 40) / dgain, rounded down a little, in 32-bit math */
    const uint32_t lim = (30u << 24) / (((uint32_t)dgain >> 8) + 1u);
    const int32_t xmax = lim > (0x7fffffffu >> 8) ? 0x7fffffff : (int32_t)(lim << 8);
    switch (d->type) {
    case VS_D_SOFT:
        if (!s) { DIRT_LOOP(wet = soft_i(u)) }
        else { DIRT_LOOP(wet = soft_i(u); wet += MULQ(clampi32(u, -Q24, Q24) - wet, s, 24)) }
        break;
    case VS_D_HARD:
        DIRT_LOOP(wet = clampi32(deadzone(u, dz_t, dz_inv), -Q24, Q24))
        break;
    case VS_D_FOLD:
        DIRT_LOOP(int32_t f = ((MULQ(u, fold_mul, 24) + Q24) >> 2) & (Q24 - 1);
                  wet = f < (Q24 >> 1) ? 4 * f - Q24 : 3 * Q24 - 4 * f)
        break;
    case VS_D_RECT:
        DIRT_LOOP(int32_t h = u > 0 ? u : 0;
                  wet = soft_i(2 * (s ? h + MULQ(iabs(u) - h, s, 24) : h)))
        break;
    case VS_D_FUZZ:
        DIRT_LOOP(int32_t y = deadzone(u, dz_t, dz_inv);
                  y = y > 0 ? MULQ(y, K_Q24(2.5), 24) : MULQ(y, K_Q24(0.6), 24);
                  wet = clampi32(MULQ(soft_i(y), K_Q24(1.3), 24), -K_Q24(0.7), Q24))
        break;
    default:   /* RASP */
        DIRT_LOOP(int32_t a = iabs(u); if (a > Q24) a = Q24;
                  int32_t r = root(a);
                  if (s) r = r + MULQ(root(r) - r, s, 24);
                  wet = u < 0 ? -r : r)
        break;
    }
}
#undef DIRT_LOOP
VS_INLINE int32_t quantize(int32_t x, int shift)
{
    if (!shift) return x;
    int32_t step = 1 << shift;
    return (x + (step >> 1)) & ~(step - 1);
}

VS_CTRL static __attribute__((noinline)) void dirt_setup(struct vs_dirt *d, int drive, int type, int shape, int bias, int mix,
                       int bits, int rate, int max_gain)
{
    d->drive_q16 = 65536 + (int32_t)((int64_t)drive * drive * max_gain * 65536 / 16129);
    d->type = (type * VS_NDIST) >> 7;
    d->shape = shape * 132104;
    d->bias = (bias - 64) * 209715;                      /* +-0.8 */
    d->mix = mix >= 127 ? Q24 : mix * 132104;
    int32_t t = 0;
    if (d->type == VS_D_HARD) t = MULQ(d->shape, K_Q24(0.4), 24);
    if (d->type == VS_D_FUZZ) t = MULQ(d->shape, K_Q24(0.3), 24);
    d->dz_t = t;
    d->dz_inv = (int32_t)(((int64_t)1 << 48) / (Q24 - t + 17));
    d->fold_mul = Q24 + 3 * d->shape;
    d->bias_off = shaper(d->bias, d);
    d->shift = bits ? 25 - (16 - (bits * 14 + 63) / 127) : 0;  /* 16 -> 2 bits */
    d->hold = rate ? 1 + rate * rate * 31 / 16129 : 1;
}

/* ------------------------------------------------------------------ */
/* Parameter mapping (panel task, integers only)                       */
/* ------------------------------------------------------------------ */
/* TUNE: semitones from E0 (20.6 Hz), 0..84; step notes: a minor scale above it */
static const uint16_t semi_q15[12] = { 32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858 };
VS_CTRL static int tune_semi(int v) { return (v * 84 + 63) / 127; }
/* The step notes' scale, kept in the unused GLOBAL "pattern"
 * byte of the master parameters: 0 = natural minor, as before. */
#define VS_NSCALES 9
static const uint16_t scale_mask[VS_NSCALES] = {     /* bit n: semitone n above the root */
    0x5ad, 0x5ab, 0x56b, 0x6ad, 0x9ad, 0x5b3, 0xab5, 0x4a9, 0xfff };
static const char *const scale_names[VS_NSCALES] = {
    "MINOR", "PHRYGIAN", "LOCRIAN", "DORIAN", "HARM MIN", "PHRYG DOM", "MAJOR", "MIN PENTA", "CHROMATIC" };
static uint8_t scale_now[16];                        /* semitones of the 16 step notes */
static uint32_t scale_mul[16];                       /* their pitch, Q16 (in RAM for the audio side) */
VS_CTRL static void scale_build(void)
{
    unsigned m = scale_mask[st.mparam[VS_M_PATTERN] < VS_NSCALES ? st.mparam[VS_M_PATTERN] : 0], s = 0;
    for (unsigned i = 0; i < 16; ++i, ++s) {
        while (!(m >> (s % 12) & 1u)) ++s;
        scale_now[i] = (uint8_t)s;
        scale_mul[i] = ((uint32_t)semi_q15[s % 12] * 2u) << (s / 12);
    }
}
/* The project's key (PIPE and SLAB only; drums keep their TUNE): kept in the
 * unused GLOBAL "length" byte, 0-11 = C-B, anything else = each track's own
 * TUNE. A melodic track's root drops to the key's note at or below its TUNE. */
VS_CTRL static int key_shift(int tune, unsigned t)
{
    unsigned k = st.mparam[VS_M_LENGTH];
    if (k >= 12 || !VS_IS_METAL(t)) return 0;
    int off = (int)((tune_semi(tune) + 4 + 12 - k) % 12);    /* semitones down... */
    return off > tune_semi(tune) ? off - 12 : off;            /* ...or up, at the very bottom */
}
VS_CTRL static void apply_sound(void);
VS_CTRL unsigned vs_key_step(int d)
{
    unsigned k = st.mparam[VS_M_LENGTH] < 12 ? st.mparam[VS_M_LENGTH] : 12;
    if (d) { k = (k + (d > 0 ? 1u : 12u)) % 13u; st.mparam[VS_M_LENGTH] = (uint8_t)k; apply_sound(); }
    return k;
}
/* TUNE up or down an octave (12 semitones) */
VS_CTRL void vs_octave(unsigned t, int d)
{
    int s = tune_semi(st.param[t][VS_TUNE]) + (d > 0 ? 12 : -12), v = 0;
    if (s < 0 || s > 84) return;
    while (tune_semi(v) < s) ++v;
    vs_param_set(t, VS_TUNE, v);
}
VS_CTRL unsigned vs_scale_step(int d)
{
    int sc = st.mparam[VS_M_PATTERN] < VS_NSCALES ? st.mparam[VS_M_PATTERN] : 0;
    if (d) { sc = (sc + (d > 0 ? 1 : -1) + VS_NSCALES) % VS_NSCALES; st.mparam[VS_M_PATTERN] = (uint8_t)sc; scale_build(); }
    return (unsigned)sc;
}
VS_CTRL const char *vs_scale_name(unsigned sc) { return scale_names[sc < VS_NSCALES ? sc : 0]; }
#define STEP_SEMIS scale_now
#define STEP_MUL scale_mul

VS_CTRL VS_CTRL static __attribute__((noinline)) void copy(void *d, const void *a, unsigned n) { while (n--) ((uint8_t *)d)[n] = ((const uint8_t *)a)[n]; }
VS_CTRL static uint32_t powseg_q30(uint32_t x)
{
    for (int k = 0; k < 5; ++k) x = (uint32_t)(((uint64_t)x * x + (1u << 29)) >> 30);   /* ^32 */
    return x;
}

#define VS_LOW_K 262144                          /* LOW 64 = 1: as they were */
/* What is struck: the pitches of its four combs against TUNE, Q12. A comb
 * brings its own odd harmonics; PIPE's are in tune, the others' are not. */
#define VS_NMETAL 5
static const char *const metal_text[VS_NMETAL] = { "PIPE", "BAR", "SHEET", "GIRDER", "BELL" };
static const uint16_t metal_ratio[VS_NMETAL][4] = {
    { 4096, 4112, 8192, 12288 },      /* 1, a hair over 1, 2, 3 */
    { 4096, 11305, 22118, 36577 },    /* a free bar: 1, 2.76, 5.40, 8.93 */
    { 4096, 6513, 8765, 9421 },       /* a square plate: 1, 1.59, 2.14, 2.30 */
    { 4096, 4874, 7004, 9871 },       /* 1, 1.19, 1.71, 2.41 */
    { 4096, 8192, 9830, 12288 },      /* hum, prime, a minor-third tierce, quint */
};
VS_CTRL static __attribute__((noinline)) void compute_coef(struct vs_coef *c, const uint8_t *p, unsigned t, unsigned fx_on)
{
    {   int sm = tune_semi(p[VS_TUNE]);
        c->freq_inc = (uint32_t)(((uint64_t)(2006434u << (sm / 12)) * semi_q15[sm % 12]) >> 15);   }
    c->amul = tab_dec_d_q30[p[VS_DECAY]];
    c->pamt_q16 = tab_pamt_q16[p[VS_PAMT]];
    c->pmul = tab_dec_p_q30[p[VS_PDEC]];
    int h = p[VS_HOLD];
    c->hold = h ? 220 + h * h * 88200 / 16129 : 0;
    c->sub = p[VS_SUB] * p[VS_SUB] * 1248;
    c->snap = p[VS_SNAP] * 132104;
    c->ratio_q16 = tab_ratio_q16[p[VS_RATIO] >> 3];
    c->index = p[VS_INDEX] * p[VS_INDEX] * 1987;          /* 12 rad max, in turns */
    c->fmmul = tab_dec_d_q30[p[VS_FMDEC]];
    c->fdbk = p[VS_FDBK] * 33641;                          /* 1.6 rad max, in turns */
    c->noise = p[VS_NOISE] * p[VS_NOISE] * 1040;
    c->teeth = t == VS_TEETH_T && p[VS_NZTYPE] == VS_TEETH;
    c->nz_type = c->teeth ? VS_N_METAL : (p[VS_NZTYPE] * VS_NNOISE) >> 7;
    c->nzmul = tab_dec_d_q30[p[VS_NZDEC]];
    c->nz_a = tab_nz_a_q30[p[VS_NZTONE]];
    c->nz_hp = p[VS_NZTONE] >= 64;
    for (unsigned k = 0; k < 6; ++k) {
        uint64_t inc = ((uint64_t)c->freq_inc * metal_q16[k] * 2u) >> 16;
        c->metal_inc[k] = inc > 1932735283u ? 1932735283u : (uint32_t)inc;   /* 0.45 * sr */
    }
    c->click = p[VS_CLICK] * p[VS_CLICK] * 1664;
    c->punch = p[VS_PUNCH] * 184938;
    c->accent = p[VS_ACCENT] * 132104;
    c->vary = p[VS_VARY] * 132104;
    dirt_setup(&c->d, p[VS_DRIVE], p[VS_DTYPE], p[VS_SHAPE], p[VS_BIAS], p[VS_MIX],
               p[VS_BITS], p[VS_RATE], 60);
    {   /* resonant low-pass (trapezoidal SVF): cutoff = TONE, resonance = RES */
        int64_t g = tab_svf_g_q16[p[VS_TONE]];
        int64_t k = 131072 - (int64_t)p[VS_RES] * 127140 / 127;    /* 2 - 1.94 r, Q16 */
        int64_t den = 65536 + ((g * (g + k)) >> 16);                /* Q16 */
        int64_t a1 = ((int64_t)1 << 44) / den;                      /* Q28 */
        c->svf_a1 = (int32_t)a1;
        c->svf_a2 = (int32_t)((g * a1) >> 16);
        c->svf_a3 = (int32_t)((g * c->svf_a2) >> 16);
    }
    /* sends, linear: half way = half the signal into the effect (-6 dB) */
    int fx = (int)(fx_on >> t & 1u) * 132104;           /* routed to the FX or not */
    c->cho = p[VS_CHO] * fx;
    c->dly = p[VS_DLY] * fx;
    c->vrb = p[VS_VRB] * fx;
    c->duck = p[VS_DUCK] * 132104;
    c->level = p[VS_LEVEL] * p[VS_LEVEL] * 1040;
    const int lane = t == 0 && p[VS_DUCK];                  /* KICK in its lane: dead centre, PAN is LOW */
    uint32_t ph = (lane ? 64u : p[VS_PAN]) * 8454660u;           /* 0..quarter turn */
    c->pan_r = lut_sin(ph);
    c->pan_l = lut_sin(ph + 1073741824u);
    c->choke = (p[VS_CHOKE] * 4) >> 7;
    int g = p[VS_GATE];
    c->gate = g ? 441 + g * g * 26460 / 16129 : 0;
    c->pmulN = powseg_q30(c->pmul); c->amulN = powseg_q30(c->amul);
    c->fmmulN = powseg_q30(c->fmmul); c->nzmulN = powseg_q30(c->nzmul);
    {   int ks = key_shift(p[VS_TUNE], t);
        c->key_mul = ks > 0 ? semi_q15[12 - ks] : (uint32_t)semi_q15[-ks] * 2u; }
    c->rumble = 0; c->low = 0;
    if (lane) { c->rumble = p[VS_CHO] * 132104; c->low = p[VS_PAN] * VS_LOW_K; c->cho = 0; }
    c->res = VS_IS_METAL(t);
    if (c->res) {
        const uint16_t *mr = metal_ratio[(p[VS_HOLD] * VS_NMETAL) >> 7];
        static const int8_t spread[4] = { 0, 3, -2, 4 };                 /* SPREAD: up to 9, -6 and 12% off */
        for (unsigned k = 0; k < 4; ++k) {
            uint32_t rt = (uint32_t)(mr[k] * (4096 + p[VS_SUB] * spread[k])) >> 12;
            c->rlen[k] = (uint32_t)(((uint64_t)1 << 55) / ((uint64_t)c->freq_inc * rt));
        }
        c->ring_mul = c->amul;                                           /* DECAY is the metal's: RING */
        int dm = p[VS_SNAP] * 26;                                       /* DAMP: a low-pass in the loop, 0..0.81, Q12 */
        c->rdamp = dm * 4096;
        c->rcomp = dm * 4096 / (4096 - dm);                              /* it delays by d / (1 - d) samples */
        c->strike = p[VS_FDBK] * 132104;
        c->hammer = p[VS_INDEX] * 8454660;
        c->freq_inc = (uint32_t)(((uint64_t)c->freq_inc * c->ratio_q16) >> 16);   /* the thump's own pitch */
        c->amul = c->fmmul; c->amulN = c->fmmulN;                        /* and decay */
        c->index = 0; c->fdbk = 0; c->sub = 0; c->snap = 0; c->hold = 0;
    }
}

VS_CTRL static __attribute__((noinline)) void recompute_track(unsigned t)
{
    if (kit_live != kit_now) return;                        /* the pattern just changed: vs_lfo_tick sorts it out */
    compute_coef(&coef[t], st.param[t], t, st.fx_on); lock_buf[t] = -1;
}

/* ---- parameter locks (control context) ---- */
VS_CTRL int vs_lock_get(unsigned pat, unsigned s, unsigned t, unsigned p)
{
    const struct vs_lock *l = st.lock[pat % VS_PATTERNS];
    for (unsigned i = 0; i < VS_LOCKS; ++i)
        if (l[i].step == s && l[i].track == t && l[i].param == p) return l[i].value;
    return -1;
}

VS_CTRL int vs_lock_set(unsigned pat, unsigned s, unsigned t, unsigned p, int v)
{
    struct vs_lock *l = st.lock[pat % VS_PATTERNS], *free_slot = 0;
    v = v < 0 ? 0 : (v > 127 ? 127 : v);
    for (unsigned i = 0; i < VS_LOCKS; ++i) {
        if (l[i].step == s && l[i].track == t && l[i].param == p) { l[i].value = (uint8_t)v; lock_buf[t] = -1; return 0; }
        if (l[i].step == 0xff && !free_slot) free_slot = &l[i];
    }
    if (!free_slot) return -1;
    free_slot->track = (uint8_t)t; free_slot->param = (uint8_t)p; free_slot->value = (uint8_t)v;
    free_slot->step = (uint8_t)s;
    lock_buf[t] = -1;
    return 0;
}

VS_CTRL unsigned vs_lock_clear(unsigned pat, unsigned s, unsigned t)
{
    struct vs_lock *l = st.lock[pat % VS_PATTERNS];
    unsigned n = 0;
    for (unsigned i = 0; i < VS_LOCKS; ++i)
        if (l[i].step != 0xff && l[i].track == t && (s == 0xff || l[i].step == s)) { l[i].step = 0xff; ++n; }
    if (t < VS_TRACKS) lock_buf[t] = -1;
    return n;
}

#if !defined(__GCC_PI32V2__)   /* the host tests' */
VS_CTRL unsigned vs_lock_count(unsigned pat)
{
    unsigned n = 0;
    for (unsigned i = 0; i < VS_LOCKS; ++i) n += st.lock[pat % VS_PATTERNS][i].step != 0xff;
    return n;
}
#endif

/* The pattern the next bar plays, or with `far` the one after this, bars away or not */
VS_CTRL static unsigned pattern_after(int far)
{
    if (st.song_on && st.song_len) {                        /* the song may be about to move on */
        const unsigned sp = song_pos < st.song_len ? song_pos : 0;
        if (!running) return st.song[song_from < st.song_len ? song_from : 0].pattern;
        if ((tick && song_bar + 1u >= st.song[sp].bars) || (far && pattern_pending == 0xff)) return st.song[(sp + 1u) % st.song_len].pattern;
    }
    const unsigned q = pattern_pending;
    return q != 0xff ? q : st.current;
}

VS_CTRL void vs_locks_prepare(void)
{
    static unsigned rr;
    uint32_t T = running ? tick : 0;                        /* the next step to play */
    const unsigned pi = T & 15u ? st.current : pattern_after(0);
    const int own = pi == kit_live;
    const struct vs_pattern *p = &st.pattern[pi];
    const struct vs_lock *l = st.lock[pi];
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        if (lock_buf[t] >= 0 && lock_tick[t] == T && lock_pat[t] == pi) continue;   /* ready */
        unsigned len = p->length[t]; if (!len || len > VS_MAX_STEPS) len = 16;
        unsigned pos = (unsigned)(T % len);
        uint8_t pv[VS_NPARAM]; int any = 0;
        copy(pv, own ? st.param[t] : st.kit[pi].param[t], VS_NPARAM);
        for (unsigned i = 0; i < VS_LOCKS; ++i)
            if (l[i].step == pos && l[i].track == t && l[i].param < VS_NPARAM) { pv[l[i].param] = l[i].value; any = 1; }
        lock_buf[t] = -1;
        if (!any || !(p->steps[t][pos] & VS_STEP_ON)) continue;
        unsigned busy = 0;                                  /* buffers other tracks are waiting on */
        for (unsigned u = 0; u < VS_TRACKS; ++u)
            if (u != t && lock_buf[u] >= 0 && lock_tick[u] == T) busy |= 1u << lock_buf[u];
        int b = -1;
        for (unsigned k = 0; k < LOCK_BUFS && b < 0; ++k) { unsigned c = (rr + k) % LOCK_BUFS; if (!(busy >> c & 1u)) b = (int)c; }
        if (b < 0) continue;                                /* more locked tracks than buffers */
        rr = (unsigned)b + 1u;
        compute_coef(&lock_coef[b], pv, t, own ? st.fx_on : st.kit[pi].fx_on);
        lock_tick[t] = T; lock_pat[t] = (uint8_t)pi;
        lock_buf[t] = (int8_t)b;
    }
}

VS_CTRL static __attribute__((noinline)) void recompute_master(struct vs_master *o, const uint8_t *p)
{
    o->ch_rate = tab_chorus_inc[p[VS_M_CHRATE]];
    o->ch_depth_q16 = p[VS_M_CHDEPTH] * 136545;              /* 6 ms max, samples Q16 */
    o->ch_width = (uint32_t)p[VS_M_CHWIDTH] * 16909320u;     /* up to half a turn */
    o->ch_ret = p[VS_M_CHRET] * p[VS_M_CHRET] * 1560;
    o->dl_fdbk = p[VS_M_DLFDBK] * 129453;                    /* up to 0.98: always decays */
    o->dl_tone = tab_dltone_q30[p[VS_M_DLTONE]];
    o->dl_dirt_q16 = 65536 + p[VS_M_DLDIRT] * 3096;
    /* DIRT drives the saturator but is divided back out, so small repeats
     * keep unity gain and only FDBK sets how long the echoes last. */
    o->dl_dirt_inv = (int32_t)(((int64_t)Q24 << 16) / o->dl_dirt_q16);
    o->rv_fb = K_Q24(0.70) + p[VS_M_RVSIZE] * 36990;
    {   int32_t d = p[VS_M_RVDAMP] * 79262;             /* per full-rate sample... */
        o->rv_damp = (int32_t)(((int64_t)d * d) >> 24); }   /* ...squared: per half-rate sample */
    o->rv_gate_hold = p[VS_M_RVGATE] ? 882 + p[VS_M_RVGATE] * 17640 / 127 : 0;
    o->rv_ret = p[VS_M_RVRET] * p[VS_M_RVRET] * 1560;
    dirt_setup(&o->d, p[VS_M_DRIVE], p[VS_M_DTYPE], p[VS_M_SHAPE], p[VS_M_BIAS], p[VS_M_MIX],
               p[VS_M_BITS], 0, 20);
    o->tone = tab_tone_q30[p[VS_M_TONE]];
    o->out = p[VS_M_OUT] * p[VS_M_OUT] * 1248;
    unsigned bpm = p[VS_M_TEMPO] ? p[VS_M_TEMPO] : 120;
    o->step_q8 = 169344000u / bpm;                           /* samples per 16th, Q8 */
    o->swing_q16 = p[VS_M_SWING] * 170;                      /* up to 0.33 */
    unsigned d = (p[VS_M_DLTIME] * 12) >> 7;
    uint32_t len = (uint32_t)(((uint64_t)o->step_q8 * div_x12[d]) / (12u * 256u));
    if (len > DLY_SPAN - 32) len = DLY_SPAN - 32;
    if (len < 16) len = 16;
    o->dl_target_q16 = len << 16;
}

/* ------------------------------------------------------------------ */
/* Defaults                                                            */
/* ------------------------------------------------------------------ */
static const uint8_t default_kit[VS_TRACKS][VS_NPARAM] = {
    /* TUN DEC PAM PDE  HLD SUB SNP RES  RAT IDX FMD FDB  NZ  NZT NZD NZC  CLK PUN ACC VAR  DRV TYP SHP BIA  BIT RTE TON MIX  CHO DLY VRB DUK  LVL PAN CHK GAT */
    {  18, 108,  36,  72,   14,  20,   0,   0,   20,   0,  50,   0,    0,   0,  20,  64,   40,  20,  64,   0,    0,   0,   0,  64,    0,   0, 127, 127,    0,   0,   0,  70,  112,  64,   0,   0 }, /* KICK: a clean 808, long, in its own lane */
    {  60,  62,  30,  40,    0,   0,  40,  10,   28,  60,  45,  30,  105,   0,  78,  85,   55,  50,  64,   6,   78,  90,  40,  80,    0,   0, 110, 127,    0,  15,  70,   0,  100,  64,   0,   0 }, /* SNAR: fuzz, into the big room */
    {  36,  84,   0,  30,   13,  10,  45,   0,   20,  95,  28,  45,   40,   0,  22,  60,   45,  40,  70,   3,   58,  10,  30,  70,    0,   0, 112, 127,    0,   0,   5,  80,   98,  64,   0,   0 }, /* PIPE: E2, struck with a thump, driven */
    { 100,  35,   0,  10,    0,   0,   0,   0,  124, 100,  59,  60,   90,  64,  35, 115,   20,  20,  80,  15,   50, 115,   0,  64,    0,   0, 127, 127,   20,   0,  10,  30,   72,  80,  40,   0 }, /* HATC */
    { 100,  67,   0,  10,    0,   0,   0,   0,  124, 100,  59,  60,   90,  64,  69, 115,   20,  20,  80,  15,   50, 115,   0,  64,    0,   0, 127, 127,   20,  25,  20,  30,   68,  46,  40,   0 }, /* HATO */
    {  36,  80,  60,  60,    0,  30,  55,  25,   20,  40,  59,  20,   15,   0,  40,  50,   40,  50,  64,   0,   82,  30,  40,  64,    0,   0,  85, 127,   30,  20,  40,  30,   86,  44,   0,   0 }, /* TOM: hard-clipped, pitched by the steps */
    {  56,  90,   0,  30,   65,  40,  25,   0,   36,  50,  24,  50,   95,  64,  30,  90,   70,  20,  70,   4,   48,  30,  20,  64,    0,   0, 118, 127,   40,  45,  45,  50,   84,  84,   0,   0 }, /* SLAB: a noise burst into sheet metal */
    {  35,  55,  50,  50,    0,  20,  70,  30,    4,  50,  30, 100,  110,   0,  59,  30,  100, 100,  64,   0,   90,  70,  90,  64,   60,  30,  80, 127,    0,  25,  50,  20,   88,  64,   0,  40 }, /* STMP: crushed metal */
};
static const uint8_t default_master[VS_NMPARAM] = {
    30, 100, 110, 110,   /* chorus */
    80, 70, 76, 50,      /* delay: 1/8D */
    112, 55, 0, 104,     /* reverb: ungated (GATE for the gated sound) */
    18, 10, 0, 64,       /* master dirt: a little soft glue */
    0, 120, 127, 112,    /* output: bits, tone, mix, out */
    90, 0, 4, 1          /* tempo 90, swing, key E, phrygian */
};

#define ON  VS_STEP_ON
#define ACC (VS_STEP_ON | VS_STEP_ACCENT)
#define R2  (VS_STEP_ON | (1u << 2))
#define R3  (VS_STEP_ON | (2u << 2))
#define R4  (VS_STEP_ON | VS_STEP_ACCENT | (3u << 2))
#define N(d)  (VS_STEP_ON | (d) << 4)                    /* note: minor-scale degree */
#define NA(d) (VS_STEP_ON | VS_STEP_ACCENT | (d) << 4)


/* The stock projects: BLACK MOTOR, hard industrial made for the metal engines,
 * two slower ones built like it, and two of dark ambient. Each is the drums of
 * a pair: IKLwA, the synth sibling, has the rest under the same names, with the
 * same tempo, key and pattern numbers.
 * One string per pattern, its tracks KICK SNAR PIPE HATC HATO TOM SLAB STMP
 * split by '|': . off, x hit, X accent, r 2 hits, R 3 hits, W 4 hits accented,
 * 0-9 a-f a note (scale degree), A-P an accented note; ',' is four empty steps,
 * ';' eight. In BLACK MOTOR a string is as long as its track (lengths differ on
 * purpose). In the others every track is 64 steps: the string goes round and
 * round, and what follows a '>' is its end.
 * In the industrial ones TOM is a folded bass, and PIPE and SLAB are struck,
 * never played as tunes. In the ambient ones they ring and may sing. */
#define VS_STOCK_PATS 13
static const char stock_names[VS_STOCKS][VS_NAME_LEN + 1] = { "BLACK MOTOR ", "SLOW HAMMER ", "TAR ENGINE  ", "COLD FURNACE", "DEAD WEIGHT " };
static const uint8_t stock_first[VS_STOCKS + 1] = { 0, 3, 6, 9, 11, VS_STOCK_PATS };
static const uint8_t stock_global[VS_STOCKS][4] = { { 147, 0, 4, 2 }, { 112, 0, 2, 0 }, { 100, 0, 0, 1 }, { 92, 0, 4, 2 }, { 80, 0, 1, 2 } };   /* tempo, swing, key, scale */
static const char *const stock_pat[VS_STOCK_PATS] = {
    /* BLACK MOTOR */
    /* the engine turning over: four to the floor, a clank every three */
    "X...X...X...X...X...X...X...X.xx|....X.......X...|A..0..B..0..|x.xxx.xxx.xxx.xr|..X...X...X...X.|..00..0...00..1.|................A...............|..........x....r",
    /* the drill */
    "X...X...X...X.xxX...X..xX...xxxx|............X..R....X.......X.rR|A..0.1..4.|xxxxxxxxxxxxxxrx|..x...x...x...x.|0.00.00.0.00.001|....A.......A...|.x..x..x.r..",
    /* flat out */
    "X..xX..xX..xX.xxX..xX..xX.xxXRRW|....X.......X.RR|0A00B00A00E0|xrxxxrxxxrxxxrxr|..X...X...X...X.|.00.100..00.4001|A.......A.....0.|......X..r...XxW",
    /* SLOW HAMMER: dark ambient, D minor. Muted drums a long way off, and most tracks silent */
    /* first light: a bowl, a gong and the kick's heartbeat */
    "X...,;X.,x.;||0...;4...,2...;|||0...,;;;>5...,;;;|.>4...;;|;;x...,;",
    /* half time, under water */
    "X.;x.,X...,;|;x...,|0.,4.,2...7.,4.;|,x...,x..x||0...,;;;>3...,;;;||",
    /* the gong takes over */
    "X.;x.,|;x...,||||0...,;5...,;|7.,4...2.,0...,;|;x...,;",
    /* TAR ENGINE: darker still, C phrygian */
    /* under it */
    "X.x.,;;;|||||0...,;;;|,0..,;1,;|x...,;;",
    /* something turns, never quite in time */
    "X.x.,;;x...,|;;;x...,|.0..4..1...;|..,x.;x...||0...,;;;>1...,;;;||",
    /* it breathes */
    "X.x...,x.,|;x...,|0...,4...,1...,0...,||,;x...;;|0...,;1...,;|.>7...,;|x...,;;;",
    /* COLD FURNACE */
    /* half-time snare, the kick goes on */
    "X...>X...X...X.,x.|;X...,|A..A,;|x...x.x.|..,;X.|0...0.0...0.,>0...0.0...0.1...|A...,;;;|,;;x...",
    /* lit */
    "X...X..xX...X...>X...X..xX...XRRW|;X...,>;X.,rR|A...0.,|x.x.|..X.|0.0...1.0...,>0.0...4.4...1...|A...,;0...,;|x...;",
    /* DEAD WEIGHT */
    /* dragged */
    "X...>X...X...X...X..x|;X...,|A.;0.,|x.x.|..,X.;|0..0,0...,>0..0,0...1...|.>A...,;;;|,x...,;",
    /* dropped */
    "X.x.X...X...X...>X.x.X...X...XRRW|;X...,>;X..x..rR|A.,0.,|x.x.x.x.x.x.x.xx|..X.|000.,0...,>000.,444.1...|A...,;;|..x.,;>..x.;W...",
};
/* What is different from the shipped kit: patterns (a bit each), track (8 the
 * effects, 9 the LFOs: track * 8 + which * 4 + DEST RATE DEPTH SHAPE), parameter, value. */
#define LF(t, i, k) ((t) * 8 + (i) * 4 + (k))
#define SK(q, t, p, v) { (q) & 255u, (q) >> 8, t, p, v }
#define ALL  0x1fffu
#define BM   0x0007u
#define SH   0x0038u
#define TE   0x01c0u
#define CF   0x0600u
#define DW   0x1800u
#define SLOW (CF | DW)
#define AMB (SH | TE)
static const uint8_t stock_set[][5] = {
    /* KICK: the 808, shorter and a little driven */
    SK(ALL, 0, VS_TUNE, 24), SK(ALL, 0, VS_DECAY, 86), SK(ALL, 0, VS_SUB, 30), SK(ALL, 0, VS_CLICK, 60), SK(ALL, 0, VS_DRIVE, 22),
    SK(ALL, 0, VS_DUCK, 80), SK(ALL, 0, VS_LEVEL, 116),
    /* SNAR: a slab of fuzz, cut off */
    SK(ALL, 1, VS_TUNE, 54), SK(ALL, 1, VS_DECAY, 60), SK(ALL, 1, VS_NOISE, 120), SK(ALL, 1, VS_NZDEC, 74), SK(ALL, 1, VS_DRIVE, 104),
    SK(ALL, 1, VS_VRB, 46), SK(ALL, 1, VS_LEVEL, 116),
    /* PIPE: a girder hit with a hammer, folded */
    SK(ALL, 2, VS_TUNE, 62), SK(ALL, 2, VS_DECAY, 72), SK(ALL, 2, VS_PAMT, 24), SK(ALL, 2, VS_HOLD, 90), SK(ALL, 2, VS_SUB, 84),
    SK(ALL, 2, VS_NOISE, 80), SK(ALL, 2, VS_CLICK, 90), SK(ALL, 2, VS_DRIVE, 78), SK(ALL, 2, VS_DTYPE, 52), SK(ALL, 2, VS_SHAPE, 50),
    SK(ALL, 2, VS_BIAS, 64), SK(ALL, 2, VS_TONE, 122), SK(ALL, 2, VS_DUCK, 50), SK(ALL, 2, VS_LEVEL, 112), SK(ALL, 2, VS_PAN, 50),
    /* the hats: rasped, out of the kick's way */
    SK(ALL, 3, VS_DRIVE, 80), SK(ALL, 3, VS_LEVEL, 76), SK(ALL, 3, VS_DUCK, 60), SK(ALL, 4, VS_DRIVE, 86), SK(ALL, 4, VS_DECAY, 58),
    SK(ALL, 4, VS_LEVEL, 80), SK(ALL, 4, VS_DUCK, 70),
    /* TOM: the wavefolded bass */
    SK(ALL, 5, VS_TUNE, 36), SK(ALL, 5, VS_DECAY, 66), SK(ALL, 5, VS_PAMT, 20), SK(ALL, 5, VS_PDEC, 40), SK(ALL, 5, VS_HOLD, 22),
    SK(ALL, 5, VS_SUB, 60), SK(ALL, 5, VS_RATIO, 20), SK(ALL, 5, VS_INDEX, 56), SK(ALL, 5, VS_FMDEC, 66), SK(ALL, 5, VS_FDBK, 40),
    SK(ALL, 5, VS_NOISE, 0), SK(ALL, 5, VS_DRIVE, 60), SK(ALL, 5, VS_DTYPE, 52), SK(ALL, 5, VS_SHAPE, 60), SK(ALL, 5, VS_TONE, 92),
    SK(ALL, 5, VS_RES, 40), SK(ALL, 5, VS_CHO, 0), SK(ALL, 5, VS_DLY, 0), SK(ALL, 5, VS_VRB, 0), SK(ALL, 5, VS_DUCK, 110),
    SK(ALL, 5, VS_LEVEL, 108), SK(ALL, 5, VS_PAN, 64),
    /* SLAB: sheet metal, torn */
    SK(ALL, 6, VS_TUNE, 40), SK(ALL, 6, VS_DECAY, 84), SK(ALL, 6, VS_SUB, 90), SK(ALL, 6, VS_DRIVE, 90), SK(ALL, 6, VS_DTYPE, 100),
    SK(ALL, 6, VS_SHAPE, 60), SK(ALL, 6, VS_CHO, 0), SK(ALL, 6, VS_DLY, 0), SK(ALL, 6, VS_VRB, 60), SK(ALL, 6, VS_DUCK, 70), SK(ALL, 6, VS_LEVEL, 112),
    SK(ALL, 6, VS_PAN, 78),
    /* STMP: ring-modulated noise, crushed */
    SK(ALL, 7, VS_NZTYPE, 110), SK(ALL, 7, VS_TUNE, 74), SK(ALL, 7, VS_NZTONE, 90), SK(ALL, 7, VS_NZDEC, 66), SK(ALL, 7, VS_TONE, 116),
    SK(ALL, 7, VS_DRIVE, 104), SK(ALL, 7, VS_DLY, 0), SK(ALL, 7, VS_VRB, 20), SK(ALL, 7, VS_DUCK, 50), SK(ALL, 7, VS_LEVEL, 108),
    /* the room: small, dark and shut early; the whole mix clipped */
    SK(ALL, 8, VS_M_RVSIZE, 80), SK(ALL, 8, VS_M_RVGATE, 40), SK(ALL, 8, VS_M_RVRET, 96), SK(ALL, 8, VS_M_DRIVE, 34),
    SK(ALL, 8, VS_M_SHAPE, 50), SK(ALL, 8, VS_M_TONE, 127), SK(ALL, 8, VS_M_OUT, 112),
    SK(SLOW, 0, VS_DECAY, 100),
    /* in key: KICK on the fifth or the root, TOM on the root */
    SK(SH, 0, VS_TUNE, 26), SK(TE, 0, VS_TUNE, 23), SK(CF, 0, VS_TUNE, 18), SK(SH, 5, VS_TUNE, 33), SK(TE, 5, VS_TUNE, 30), SK(DW, 5, VS_TUNE, 32),
    /* the slower, the longer it all rings; the slowest two in a big room with no gate */
    SK(SLOW, 5, VS_DECAY, 86), SK(SLOW, 5, VS_HOLD, 50), SK(SLOW, 6, VS_DECAY, 104), SK(SLOW, 2, VS_DECAY, 92),
    SK(SLOW, 1, VS_NZDEC, 92), SK(SLOW, 1, VS_DECAY, 74), SK(SLOW, 8, VS_M_RVGATE, 0), SK(SLOW, 8, VS_M_RVSIZE, 100), SK(SLOW, 7, VS_NZDEC, 84),
    /* what is struck, and what with */
    SK(0x0402u, 2, VS_HOLD, 38), SK(0x0402u, 2, VS_TUNE, 72), SK((CF | DW), 2, VS_TUNE, 46), SK(0x1004u, 2, VS_DTYPE, 100),
    SK(0x0a00u, 6, VS_HOLD, 38), SK(0x0a00u, 6, VS_TUNE, 28), SK(0x1000u, 6, VS_HOLD, 114),
    /* TOM: rasped flat out */
    SK(0x1004u, 5, VS_DTYPE, 100), SK(0x0400u, 5, VS_RATIO, 60),
    /* STMP: metal in some, white noise in others */
    SK(0x0201u, 7, VS_NZTYPE, 64), SK(0x0c00u, 7, VS_NZTYPE, 0), SK(0x1004u, 7, VS_LEVEL, 100),
    /* the LFOs: TOM's folds open and close, PIPE bends out of shape, STMP and HATC never the same twice */
    SK(ALL, 9, LF(5, 0, 0), VS_SHAPE + 1), SK(ALL, 9, LF(5, 0, 1), 5), SK(ALL, 9, LF(5, 0, 2), 116), SK(ALL, 9, LF(5, 0, 3), 1),
    SK(ALL, 9, LF(5, 1, 0), VS_INDEX + 1), SK(ALL, 9, LF(5, 1, 1), 1), SK(ALL, 9, LF(5, 1, 2), 96), SK(ALL, 9, LF(5, 1, 3), 4),
    SK(ALL, 9, LF(2, 0, 0), VS_SUB + 1), SK(ALL, 9, LF(2, 0, 1), 6), SK(ALL, 9, LF(2, 0, 2), 100), SK(ALL, 9, LF(2, 0, 3), 0),
    SK(ALL, 9, LF(3, 0, 0), VS_DECAY + 1), SK(ALL, 9, LF(3, 0, 1), 1), SK(ALL, 9, LF(3, 0, 2), 82), SK(ALL, 9, LF(3, 0, 3), 4),
    SK(ALL, 9, LF(7, 0, 0), VS_TUNE + 1), SK(ALL, 9, LF(7, 0, 1), 0), SK(ALL, 9, LF(7, 0, 2), 94), SK(ALL, 9, LF(7, 0, 3), 4),
    SK(ALL, 7, VS_SUB, 0),
    SK(ALL, 7, VS_DECAY, 40),
    SK(ALL, 7, VS_NOISE, 120),
    /* the ambient ones: no dirt, everything dull and far away, FX on all but KICK; STMP is a breath */
    SK(AMB, 9, LF(8, 0, 0), 0xfe), SK(AMB, 9, LF(5, 1, 1), 6), SK(AMB, 9, LF(5, 1, 3), 0), SK(AMB, 9, LF(7, 0, 0), VS_TONE + 1), SK(AMB, 9, LF(7, 0, 1), 5), SK(AMB, 9, LF(7, 0, 3), 0),
    SK(AMB, 0, VS_DECAY, 96), SK(AMB, 0, VS_SUB, 10), SK(AMB, 0, VS_CLICK, 0), SK(AMB, 0, VS_DRIVE, 0), SK(AMB, 0, VS_TONE, 70), SK(AMB, 0, VS_DUCK, 50), SK(AMB, 0, VS_LEVEL, 94),
    SK(AMB, 1, VS_TUNE, 48), SK(AMB, 1, VS_DECAY, 50), SK(AMB, 1, VS_NOISE, 60), SK(AMB, 1, VS_NZDEC, 80), SK(AMB, 1, VS_CLICK, 0), SK(AMB, 1, VS_DRIVE, 0), SK(AMB, 1, VS_TONE, 62), SK(AMB, 1, VS_VRB, 110), SK(AMB, 1, VS_LEVEL, 104),
    SK(AMB, 2, VS_DECAY, 112), SK(AMB, 2, VS_PAMT, 0), SK(AMB, 2, VS_HOLD, 114), SK(AMB, 2, VS_SUB, 6), SK(AMB, 2, VS_SNAP, 60), SK(AMB, 2, VS_INDEX, 50), SK(AMB, 2, VS_NOISE, 40), SK(AMB, 2, VS_CLICK, 10), SK(AMB, 2, VS_DRIVE, 0), SK(AMB, 2, VS_TONE, 84), SK(AMB, 2, VS_DLY, 70), SK(AMB, 2, VS_VRB, 110), SK(AMB, 2, VS_LEVEL, 124),
    SK(AMB, 3, VS_DRIVE, 0), SK(AMB, 3, VS_TONE, 100), SK(AMB, 3, VS_DLY, 60), SK(AMB, 3, VS_VRB, 60), SK(AMB, 3, VS_LEVEL, 72),
    SK(AMB, 4, VS_DRIVE, 0), SK(AMB, 4, VS_TONE, 90), SK(AMB, 4, VS_VRB, 110), SK(AMB, 4, VS_LEVEL, 72),
    SK(AMB, 5, VS_DECAY, 118), SK(AMB, 5, VS_PAMT, 0), SK(AMB, 5, VS_HOLD, 80), SK(AMB, 5, VS_SUB, 20), SK(AMB, 5, VS_INDEX, 14), SK(AMB, 5, VS_FDBK, 0), SK(AMB, 5, VS_DRIVE, 0), SK(AMB, 5, VS_TONE, 64), SK(AMB, 5, VS_RES, 0), SK(AMB, 5, VS_CHO, 80), SK(AMB, 5, VS_VRB, 90), SK(AMB, 5, VS_LEVEL, 54),
    SK(AMB, 6, VS_TUNE, 64), SK(AMB, 6, VS_DECAY, 118), SK(AMB, 6, VS_HOLD, 38), SK(AMB, 6, VS_SUB, 0), SK(AMB, 6, VS_SNAP, 16), SK(AMB, 6, VS_INDEX, 80), SK(AMB, 6, VS_NOISE, 127), SK(AMB, 6, VS_CLICK, 100), SK(AMB, 6, VS_FDBK, 110), SK(AMB, 6, VS_NZDEC, 60), SK(AMB, 6, VS_DRIVE, 0), SK(AMB, 6, VS_TONE, 104), SK(AMB, 6, VS_DLY, 90), SK(AMB, 6, VS_VRB, 120), SK(AMB, 6, VS_LEVEL, 114),
    SK(AMB, 7, VS_DECAY, 0), SK(AMB, 7, VS_INDEX, 0), SK(AMB, 7, VS_NZTYPE, 0), SK(AMB, 7, VS_NZDEC, 118), SK(AMB, 7, VS_NZTONE, 40), SK(AMB, 7, VS_TONE, 60), SK(AMB, 7, VS_CLICK, 0), SK(AMB, 7, VS_PUNCH, 0), SK(AMB, 7, VS_DRIVE, 0), SK(AMB, 7, VS_BITS, 0), SK(AMB, 7, VS_RATE, 0), SK(AMB, 7, VS_VRB, 110), SK(AMB, 7, VS_GATE, 0), SK(AMB, 7, VS_LEVEL, 98),
    SK(AMB, 8, VS_M_DLFDBK, 92), SK(AMB, 8, VS_M_DLTONE, 60), SK(AMB, 8, VS_M_RVSIZE, 124), SK(AMB, 8, VS_M_RVGATE, 0), SK(AMB, 8, VS_M_RVRET, 124), SK(AMB, 8, VS_M_DRIVE, 0), SK(AMB, 8, VS_M_TONE, 105), SK(AMB, 8, VS_M_OUT, 120),
};
#undef SK
#undef LF
#undef ALL
#undef BM
#undef SH
#undef TE
#undef CF
#undef DW
#undef SLOW
#undef AMB
/* the locks: pattern << 3 | track, step, parameter, value */
#define DL(q, t, s, p, v) { (q) << 3 | (t), s, p, v }
static const uint8_t stock_locks[][4] = {
    DL(0, 0, 31, VS_TUNE, 44), DL(0, 2, 6, VS_HOLD, 114), DL(0, 5, 14, VS_SHAPE, 127), DL(0, 1, 12, VS_NZDEC, 92),
    DL(1, 0, 14, VS_TUNE, 40), DL(1, 0, 31, VS_TUNE, 50), DL(1, 1, 31, VS_TUNE, 76), DL(1, 2, 5, VS_HOLD, 65), DL(1, 5, 15, VS_DTYPE, 100),
    DL(2, 0, 29, VS_TUNE, 34), DL(2, 0, 30, VS_TUNE, 44), DL(2, 0, 31, VS_TUNE, 56), DL(2, 2, 10, VS_DECAY, 100), DL(2, 7, 15, VS_BITS, 116),
    DL(9, 0, 0, VS_DECAY, 108), DL(9, 0, 62, VS_TUNE, 44), DL(9, 1, 56, VS_VRB, 110), DL(9, 5, 60, VS_SHAPE, 127),
    DL(10, 0, 61, VS_TUNE, 32), DL(10, 0, 62, VS_TUNE, 40), DL(10, 0, 63, VS_TUNE, 50), DL(10, 1, 56, VS_VRB, 100), DL(10, 1, 63, VS_TUNE, 80), DL(10, 2, 20, VS_HOLD, 114),
    DL(11, 0, 0, VS_DECAY, 110), DL(11, 0, 63, VS_TUNE, 44), DL(11, 1, 56, VS_VRB, 110), DL(11, 2, 48, VS_HOLD, 114),
    DL(12, 0, 61, VS_TUNE, 34), DL(12, 0, 62, VS_TUNE, 44), DL(12, 0, 63, VS_TUNE, 56), DL(12, 1, 56, VS_VRB, 110), DL(12, 1, 63, VS_TUNE, 80), DL(12, 6, 48, VS_HOLD, 38), DL(12, 7, 60, VS_BITS, 116),
};
#undef DL
/* the punch-in lane: pattern << 2 | row (SWARM RELAPSE RUPTURE), steps 1-8, steps 9-16 */
static const uint8_t stock_punch[][3] = {
    { 2 << 2 | 2, 0, 0xc0 },
};
/* One pattern from its string; a track with nothing in it stays empty */
VS_CTRL static void read_pattern(unsigned q, const char *c, unsigned len)
{
    for (unsigned t = 0; t < VS_TRACKS; ++t, ++c) {
        uint8_t buf[VS_MAX_STEPS];
        unsigned n = 0, end = VS_MAX_STEPS;                 /* steps read; where the end begins */
        for (; *c && *c != '|'; ++c) {
            char ch = *c; uint8_t v = 0;
            if (ch == '>') { end = n; continue; }
            if (ch == 'x') v = ON;
            else if (ch == 'X') v = ACC;
            else if (ch == 'r') v = R2;
            else if (ch == 'R') v = R3;
            else if (ch == 'W') v = R4;
            else if (ch >= '0' && ch <= '9') v = N(ch - '0');
            else if (ch >= 'a' && ch <= 'f') v = N(ch - 'a' + 10);
            else if (ch >= 'A' && ch <= 'P') v = NA(ch - 'A');
            for (unsigned k = ch == ',' ? 4 : ch == ';' ? 8 : 1; k && n < VS_MAX_STEPS; --k) buf[n++] = v;
        }
        if (end > n) end = n;
        const unsigned l = len ? len : n, body = l - (n - end);
        for (unsigned i = 0; n && i < l; ++i) st.pattern[q].steps[t][i] = buf[i < body ? i % end : end + i - body];
        if (l) st.pattern[q].length[t] = (uint8_t)l;
    }
}
VS_CTRL static void set_title(const char *s) { for (unsigned i = 0; i < VS_NAME_LEN; ++i) st.name[i] = s[i]; }
/* The sound in use becomes pattern q's, or the other way round */
_Static_assert(offsetof(struct vs_kit, lfo) == offsetof(struct vs_state, mparam) + VS_NFX, "a kit starts as the state does");
VS_CTRL static void kit_put(struct vs_state *s, unsigned q)
{
    struct vs_kit *k = &s->kit[q];
    copy(k, s, offsetof(struct vs_kit, lfo)); copy(k->lfo, s->lfo, sizeof k->lfo); k->fx_on = s->fx_on;
}
VS_CTRL static void kit_get(unsigned q)
{
    const struct vs_kit *k = &st.kit[q];
    copy(&st, k, offsetof(struct vs_kit, lfo)); copy(st.lfo, k->lfo, sizeof k->lfo); st.fx_on = k->fx_on;
}
VS_CTRL static void kit_all(struct vs_state *s) { for (unsigned q = 0; q < VS_PATTERNS; ++q) kit_put(s, q); }

/* SHATTER's settings: SIZE FALL, CRUSH, DROP, FADE */
VS_CTRL static void shat_defaults(struct vs_state *s)
{
    static const uint8_t d[4] = { 16, 80, 30, 10 };
    for (unsigned q = 0; q < VS_PATTERNS; ++q) copy(s->shatter[q], d, 4);
}
/* The shipped kit and master, every pattern empty (length 16), no locks or LFOs */
VS_CTRL static void kit_defaults(void)
{
    for (unsigned i = 0; i < VS_PATTERNS; ++i)
        for (unsigned t = 0; t < VS_TRACKS; ++t) {
            st.pattern[i].length[t] = 16;
            for (unsigned s = 0; s < VS_MAX_STEPS; ++s) st.pattern[i].steps[t][s] = 0;
        }
    for (unsigned t = 0; t < VS_TRACKS; ++t)
        for (unsigned p = 0; p < VS_NPARAM; ++p) st.param[t][p] = default_kit[t][p];
    for (unsigned p = 0; p < VS_NMPARAM; ++p) st.mparam[p] = default_master[p];
    st.mute = 0; st.current = 0;
    for (unsigned t = 0; t < VS_TRACKS; ++t)
        for (unsigned i = 0; i < 2; ++i) { st.lfo[t][i][0] = 0; st.lfo[t][i][1] = 3; st.lfo[t][i][2] = 64; st.lfo[t][i][3] = 0; }
    st.slot = 0xff;
    for (unsigned t = 0; t < VS_TRACKS; ++t) st.bass[t] = 0;
    st.bass[0] = 40; st.bass[5] = 30;          /* a little extra weight on kick and tom */
    st.fx_on = (1u << 1) | (1u << 5) | (1u << 6) | (1u << 7);   /* SNAR TOM SLAB STMP to the FX */
    for (unsigned q = 0; q < VS_PATTERNS; ++q)
        for (unsigned i = 0; i < VS_LOCKS; ++i) st.lock[q][i].step = 0xff;
    { uint8_t *z = st.punch[0]; for (unsigned i = 0; i < sizeof st.punch; ++i) z[i] = 0; }
    st.song_len = 0; st.song_on = 0; st.song_stop = 0;
    shat_defaults(&st);
}
const char *vs_stock_name(unsigned i) { return i < VS_STOCKS ? stock_names[i] : 0; }
VS_CTRL void vs_engine_load_stock(unsigned n)
{
    kit_defaults(); set_title(stock_names[n]);
    copy(st.mparam + VS_NFX, stock_global[n], 4);
    kit_all(&st);
    const unsigned first = stock_first[n], pats = stock_first[n + 1] - first;
    for (unsigned q = 0; q < pats; ++q) {
        const unsigned at = first + q;
        struct vs_kit *k = &st.kit[q];
        read_pattern(q, stock_pat[at], n ? VS_MAX_STEPS : 0);
        for (unsigned i = 0; i < sizeof stock_set / sizeof stock_set[0]; ++i) {
            const uint8_t *l = stock_set[i];
            if (!((l[0] | (unsigned)l[1] << 8) >> at & 1u)) continue;
            (l[2] < VS_TRACKS ? k->param[l[2]] : l[2] == VS_TRACKS ? k->fx : k->lfo[0][0])[l[3]] = l[4];
        }
        for (unsigned i = 0; i < sizeof stock_locks / sizeof stock_locks[0]; ++i) {
            const uint8_t *l = stock_locks[i];
            if (l[0] >> 3 == at) vs_lock_set(q, l[1], l[0] & 7u, l[2], l[3]);
        }
        for (unsigned i = 0; i < sizeof stock_punch / sizeof stock_punch[0]; ++i)
            if (stock_punch[i][0] >> 2 == at) copy(&st.punch[q][(stock_punch[i][0] & 3u) * 2u], stock_punch[i] + 1, 2);
        st.song[q].pattern = (uint8_t)q; st.song[q].bars = 4;
    }
    st.song_len = (uint8_t)pats;
    kit_get(0);
}

/* NEW PROJECT (the panel names it): a tame kit to start from (the demo's sounds with the dirt,
 * crush and sends taken out), nothing in any pattern, no song.
 * Each entry: the tracks it sets (a bit each), the parameter, the value. */
static const uint8_t tame_kit[][3] = {
    { 0xff, VS_CHO, 0 }, { 0xff, VS_DLY, 0 }, { 0xff, VS_VRB, 0 }, { 0xfe, VS_DUCK, 0 },
    { 0xfe, VS_DRIVE, 20 }, { 0xff, VS_DTYPE, 0 }, { 0xff, VS_BITS, 0 }, { 0xff, VS_RATE, 0 },
    { 0x10, VS_DECAY, 80 },                     /* HATO: rings on without the drive */
};
VS_CTRL void vs_engine_new_project(void)
{
    kit_defaults();
    st.fx_on = 0;
    st.mparam[VS_M_DRIVE] = 0; st.mparam[VS_M_OUT] = 122;   /* no master dirt; OUT makes up its gain */
    for (unsigned i = 0; i < sizeof tame_kit / sizeof tame_kit[0]; ++i)
        for (unsigned t = 0; t < VS_TRACKS; ++t)
            if (tame_kit[i][0] >> t & 1u) st.param[t][tame_kit[i][1]] = tame_kit[i][2];
    kit_all(&st);
}

/* ---- LFOs (panel task) ----
 * Each track has two. DEST is one of the track's parameters, RATE a note length synced to the tempo, DEPTH up to
 * +-64 steps of that parameter, SHAPE sine, triangle, saw, square or
 * random. They move the track's working sound (coef) and leave its
 * settings alone, so a save keeps what you set. The next pattern's sound is
 * worked out here too, its LFOs where they will be. */
static const uint8_t lfo_16ths[VS_LFO_RATES] = { 1, 2, 4, 8, 16, 32, 64, 128 };
static const char *const lfo_rate_text[VS_LFO_RATES] = { "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS" };
static const char *const lfo_shape_text[VS_LFO_SHAPES] = { "SINE", "TRI", "SAW", "SQUARE", "RANDOM" };
VS_CTRL const char *vs_lfo_rate_name(unsigned r) { return lfo_rate_text[r < VS_LFO_RATES ? r : 0]; }
VS_CTRL const char *vs_lfo_shape_name(unsigned s) { return lfo_shape_text[s < VS_LFO_SHAPES ? s : 0]; }
static int16_t lfo_out[VS_TRACKS][2], lfo_rnd[VS_TRACKS][2];
static uint16_t lfo_last[VS_TRACKS][2];
static uint8_t lfo_was;                               /* tracks the LFOs moved last time */
static uint64_t lfo_q16; static uint32_t lfo_t0, lfo_at, lfo_seed = 0x2545f491u; static int lfo_run;
VS_CTRL int vs_lfo_value(unsigned t, unsigned i) { return t < VS_TRACKS && i < 2 ? lfo_out[t][i] : 0; }
/* The tracks as their LFOs have them now: the sound playing, or the next */
VS_CTRL static void lfo_pass(int next, const uint8_t (*param)[VS_NPARAM], const uint8_t (*lfo)[2][4], unsigned fx_on)
{
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        uint8_t p[VS_NPARAM];
        int any = next || (lfo_was >> t & 1u), moved = 0;   /* 1 once more after an LFO lets go: back to its settings */
        copy(p, param[t], VS_NPARAM);
        for (unsigned i = 0; i < 2; ++i) {
            const uint8_t *l = lfo[t][i];
            unsigned ph = (unsigned)((lfo_q16 / lfo_16ths[l[1] % VS_LFO_RATES]) & 0xffffu);
            int v;
            switch (l[3]) {
            case 1: v = ph < 32768u ? (int)(ph >> 6) - 256 : 768 - (int)(ph >> 6); break;   /* TRI */
            case 2: v = 256 - (int)(ph >> 7); break;                                          /* SAW, falling */
            case 3: v = ph < 32768u ? 256 : -256; break;                                      /* SQUARE */
            case 4:                                                                           /* RANDOM, held */
                if (!next && ph < lfo_last[t][i]) {
                    lfo_seed ^= lfo_seed << 13; lfo_seed ^= lfo_seed >> 17; lfo_seed ^= lfo_seed << 5;
                    lfo_rnd[t][i] = (int16_t)((int)(lfo_seed >> 20 & 511) - 256);
                }
                v = lfo_rnd[t][i]; break;
            default: v = lut_sin((uint32_t)ph << 16) >> 16; break;                            /* SINE */
            }
            if (!next) { lfo_last[t][i] = (uint16_t)ph; lfo_out[t][i] = (int16_t)v; }
            if (!l[0] || l[0] > VS_NPARAM || l[2] == 64) continue;
            any = moved = 1;
            unsigned d = l[0] - 1u;
            p[d] = (uint8_t)clampi32(p[d] + ((int)l[2] - 64) * v / 256, 0, 127);
        }
        if (!next && kit_live != kit_now) return;           /* the pattern changed under us: next time */
        if (any) compute_coef(next ? &next_coefs[t] : &coef[t], p, t, fx_on);
        if (!next) lfo_was = (uint8_t)((lfo_was & ~(1u << t)) | (unsigned)moved << t);
    }
}
VS_CTRL void vs_lfo_tick(uint32_t now)
{
    if (running != lfo_run) { lfo_run = running; if (running) lfo_t0 = now; }   /* PLAY: in step with the bar */
    int due = now - lfo_at >= 12u;
    if (due) { lfo_at = now; lfo_q16 = (uint64_t)(now - lfo_t0) * st.mparam[VS_M_TEMPO] * 4u * 65536u / 60000u; }   /* 16ths, Q16 */
    if (kit_live != kit_now) {                              /* another pattern plays: its settings, for the panel */
        kit_put(&st, kit_live); kit_live = kit_now; kit_get(kit_live);
        recompute_master(&m, st.mparam);                    /* as it is already, unless a knob came between */
        lfo_was = 0xff; due = 1;
    }
    if (due) lfo_pass(0, (const uint8_t (*)[VS_NPARAM])st.param, (const uint8_t (*)[2][4])st.lfo, st.fx_on);
    unsigned q = st.current;                                /* picked while stopped: now. Else what comes next */
    if (q == kit_live) q = pattern_after(1);
    if (q == kit_live || (!due && kit_ready == q)) return;
    if (kit_ready != q) kit_ready = 0xff;
    const struct vs_kit *k = &st.kit[q];
    uint8_t mp[VS_NMPARAM]; copy(mp, st.mparam, VS_NMPARAM); copy(mp, k->fx, VS_NFX);   /* tempo, swing, key and scale are the project's */
    recompute_master(&next_m, mp);
    lfo_pass(1, k->param, k->lfo, k->fx_on);
    __asm__ volatile("" ::: "memory");
    kit_ready = (uint8_t)q;
}

/* TEETH (STMP's NZ.TYPE, one past RING): one hit chatters on by itself, see
 * voice_trigger. It comes with its own sound: turning into it and out of it
 * swaps the track's settings with these, so STMP's own sound comes back.
 * Each pattern keeps its own, in RAM only. */
static const uint8_t teeth_patch[VS_NPARAM] = {
    88, 24, 0, 10,   0, 0, 70, 20,   88, 82, 20, 30,   60, VS_TEETH, 18, 110,   95, 100, 64, 0,
    45, 40, 20, 64,   45, 0, 125, 127,   0, 25, 30, 0,   127, 64, 0, 0 };
static uint8_t teeth_alt[VS_PATTERNS][VS_NPARAM];     /* the sound not in use */

VS_CTRL void vs_engine_apply_all(void)
{
    for (unsigned q = 0; q < VS_PATTERNS; ++q) copy(teeth_alt[q], teeth_patch, VS_NPARAM);   /* another project */
    apply_sound();
}
VS_CTRL static void apply_sound(void)
{
    kit_ready = 0xff; kit_live = kit_now = st.current;
    scale_build();
    for (unsigned t = 0; t < VS_TRACKS; ++t) recompute_track(t);
    recompute_master(&m, st.mparam);
}
VS_CTRL void vs_pattern_copy(unsigned to)
{
    const unsigned q = st.current;
    copy(&st.pattern[to], &st.pattern[q], sizeof st.pattern[to]);
    copy(st.lock[to], st.lock[q], sizeof st.lock[to]); copy(st.punch[to], st.punch[q], sizeof st.punch[to]);
    copy(teeth_alt[to], teeth_alt[q], VS_NPARAM); copy(st.shatter[to], st.shatter[q], 4);
    if (q == kit_live) kit_put(&st, to); else copy(&st.kit[to], &st.kit[q], sizeof st.kit[to]);
}
unsigned vs_pattern_live(void) { return kit_live; }

#ifndef VS_BOOT_STOCK
#define VS_BOOT_STOCK 0       /* the project on a new FM-1; the golden checks boot each in turn */
#endif
VS_CTRL void vs_engine_init(void)
{
    sin_unfold();
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        voice[t].fade = Q30; voice[t].amp = 0;
        voice[t].rng = 0x13572468u + 0x9e3779b9u * (t + 1u);   /* each voice its own noise */
    }
    vs_engine_load_stock(VS_BOOT_STOCK);
    vs_engine_apply_all();
    dly_cur = m.dl_target_q16;
}

void vs_flash_busy(int busy) { flash_busy = (uint8_t)(busy != 0); }
VS_CTRL void vs_curve_request(int target) { curve_target = (int8_t)(target < 0 ? -1 : (target < VS_TRACKS ? target : 0)); }
VS_CTRL unsigned vs_curve_read(int8_t out[64])
{
    int ct = curve_target;
    const struct vs_dirt *d = ct < 0 ? &m.d : &coef[ct].d;
    for (unsigned i = 0; i < 64; ++i) {
        int32_t x = (int32_t)(((int64_t)i * 2 * Q24) / 63) - Q24;
        int32_t y = quantize(dirt_static(d, x, 65536u), d->shift);
        y = clampi32(y, -(Q24 + Q24 / 5), Q24 + Q24 / 5);
        out[i] = (int8_t)(((int64_t)y * 100) >> 24);
    }
    return (unsigned)d->type;
}

struct vs_state *vs_state(void) { return &st; }

/* ------------------------------------------------------------------ */
/* Control-context API                                                 */
/* ------------------------------------------------------------------ */
VS_CTRL static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

VS_CTRL void vs_param_set(unsigned t, unsigned p, int v)
{
    if (t >= VS_TRACKS || p >= VS_NPARAM) return;
    v = clampi(v, 0, 127);
    if (t == VS_TEETH_T && p == VS_NZTYPE) {
        if (v == 127) v = VS_TEETH;
        uint8_t *a = st.param[t], *b = teeth_alt[kit_live];
        if ((v == VS_TEETH) != (a[p] == VS_TEETH)) {
            for (unsigned k = 0; k < VS_NPARAM; ++k) { uint8_t x = a[k]; a[k] = b[k]; b[k] = x; }
            if (v != VS_TEETH && a[p] != VS_TEETH) v = a[p];   /* back to the type it had */
        }
    }
    st.param[t][p] = (uint8_t)v;
    recompute_track(t);
}

VS_CTRL void vs_fx_route(unsigned t, int on)
{
    if (t >= VS_TRACKS) return;
    if (on) st.fx_on |= (uint8_t)(1u << t); else st.fx_on &= (uint8_t)~(1u << t);
    recompute_track(t);
}

VS_CTRL int vs_mparam_get(unsigned p) { return p < VS_NMPARAM ? st.mparam[p] : p < VS_NMPARAM_ALL ? st.shatter[kit_live][p - VS_NMPARAM] : 0; }
VS_CTRL void vs_mparam_set(unsigned p, int v)
{
    if (p >= VS_NMPARAM && p < VS_NMPARAM_ALL) { st.shatter[kit_live][p - VS_NMPARAM] = (uint8_t)clampi(v, 0, 127); return; }
    if (p >= VS_NMPARAM) return;
    if (p == VS_M_TEMPO) v = clampi(v, 40, 250);
    else if (p == VS_M_LENGTH || p == VS_M_PATTERN) return;   /* UI pseudo-params */
    else v = clampi(v, 0, 127);
    st.mparam[p] = (uint8_t)v;
    if (kit_live == kit_now) recompute_master(&m, st.mparam);
}

VS_CTRL static void ring_push(struct vs_ring *r, unsigned t, unsigned v)   /* t: track | note << 3 */
{
    uint8_t h = r->head, next = (uint8_t)((h + 1) & 63);
    if (next == r->tail) return;              /* full: drop */
    r->track[h] = (uint8_t)t; r->vel[h] = (uint8_t)v;
    __asm__ volatile("" ::: "memory");
    r->head = next;
}

VS_CTRL void vs_trigger(unsigned t, unsigned v) { if (t < VS_TRACKS) ring_push(&ring_ui, t, v ? v : 1); }
VS_CTRL void vs_trigger_note(unsigned t, unsigned v, unsigned note) { if (t < VS_TRACKS) ring_push(&ring_ui, t | (note & 15u) << 3, v ? v : 1); }
VS_CTRL void vs_note_name(unsigned t, unsigned note, char out[5])
{
    static const char nm[] = "C C#D D#E F F#G G#A A#B ";
    int c = tune_semi(t < VS_TRACKS ? st.param[t][VS_TUNE] : 0) + STEP_SEMIS[note & 15u] + 4;
    if (t < VS_TRACKS) c -= key_shift(st.param[t][VS_TUNE], t);
    int k = 0;
    out[k++] = nm[(c % 12) * 2];
    if (nm[(c % 12) * 2 + 1] != ' ') out[k++] = '#';
    out[k++] = (char)('0' + c / 12); out[k] = 0;
}
VS_CTRL void vs_trigger_midi(unsigned t, unsigned v) { if (t < VS_TRACKS) ring_push(&ring_midi, t, v ? v : 1); }
/* External MIDI clock (MIDI task): one call per grid pulse, every 6th clock
 * after Start. While pulses keep coming the steps wait for them. */
static volatile uint8_t clk_grid, clk_base;
static uint8_t clk_seen, clk_n;   /* clk_n: grid steps since PLAY */
static uint32_t clk_idle = 1u << 30;
void vs_clock_step(void) { ++clk_grid; }
void vs_transport(int run) { clk_base = clk_grid; run_request = run ? 1 : 0; }
void vs_song_from(unsigned e) { song_from = (uint8_t)(e < VS_SONG_LEN ? e : 0); }
VS_CTRL void vs_song_status(unsigned *e, unsigned *b)
{
    int on = running && st.song_on && st.song_len;
    *e = on ? song_pos : 0xffu; *b = on ? song_bar : 0u;
}
int vs_running(void) { return running; }
void vs_perf(unsigned mask) { perf_mask = mask; }
static volatile unsigned lane_now;
unsigned vs_lane_now(void) { return running ? lane_now : 0; }
void vs_shatter(unsigned mask) { shat_req = (uint8_t)mask; }
VS_CTRL void vs_pattern_select(unsigned i)
{
    if (i >= VS_PATTERNS) return;
    if (!running) { st.current = (uint8_t)i; pattern_pending = 0xff; }
    else pattern_pending = (uint8_t)i;
}
unsigned vs_pattern_pending(void) { return pattern_pending; }
unsigned vs_track_position(unsigned t) { return t < VS_TRACKS ? pos_view[t] : 0; }
unsigned vs_track_activity(unsigned t) { return t < VS_TRACKS ? activity[t] : 0; }
unsigned vs_track_hits(unsigned t) { return t < VS_TRACKS ? hit_count[t] : 0; }
unsigned vs_output_peak(void) { return peak_view; }
VS_CTRL unsigned vs_delay_view(unsigned ch, unsigned back)
{
    const int8_t *b = ch ? dly_r : dly_l; int pk = 0;
    for (unsigned i = 1; i <= 18; ++i) { int v = b[(dly_w - back - i) & (DLY_SIZE - 1)]; v = v < 0 ? -v : v; if (v > pk) pk = v; }
    return fx_dly_left > 0 ? (unsigned)pk : 0;
}
VS_CTRL unsigned vs_reverb_view(void)
{
    int pk = 0;
    for (unsigned i = 0; i < 2400; i += 5) { int v = comb_buf[i]; v = v < 0 ? -v : v; if (v > pk) pk = v; }
    pk = MULQ(MULQ(pk >> 2, m.rv_ret, 24), gate_gain, 24);
    return fx_rv_left <= 0 ? 0 : pk > 255 ? 255 : (unsigned)pk;
}


VS_CTRL void vs_record_hit(unsigned t, unsigned accent) { vs_record_note(t, accent, 0); }
VS_CTRL void vs_record_note(unsigned t, unsigned accent, unsigned note)
{
    if (t >= VS_TRACKS || !running) return;
    struct vs_pattern *p = &st.pattern[st.current];
    unsigned len = p->length[t] ? p->length[t] : 16;
    uint32_t now = tick, target = now;
    /* Past the half-way point of the current step: belongs to the next one. */
    if (countdown < current_step_len / 2) {
        target = now + 1;
        skip_tick[t] = target; skip_valid[t] = 1;   /* already heard it live */
    }
    unsigned pos = (unsigned)(target % len);
    p->steps[t][pos] = (uint8_t)(VS_STEP_ON | (accent ? VS_STEP_ACCENT : 0) | (note & 15u) << 4);
}

/* ------------------------------------------------------------------ */
/* Audio                                                               */
/* ------------------------------------------------------------------ */
VS_INLINE int32_t white_s(uint32_t *s)              /* Q24, -1..1 */
{
    uint32_t x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return (int32_t)x >> 7;
}
#define white() white_s(&noise_state)

#define FADE_Q30 K_Q30(0.995)

/* ---- the link (see vs_engine.h) ----
 * The clock is tied to the steps: each pair of steps (swing moves only the
 * second) carries 12, the first right on the step, so the two machines can't
 * drift apart. Behind an incoming clock it follows that, by way of the steps. */
#define LINK_N 64u
static uint32_t link_q[LINK_N];
static volatile uint8_t link_w, link_r, link_on;
static uint8_t link_run, link_n, link_pc, link_held, link_quiet, link_perf;   /* link_n: clocks sent this pair */
static int32_t link_wait;                               /* samples to the next clock */
static volatile uint8_t link_cue;                       /* a cue to send + 1, 0: none */

VS_RARE void link_put(uint32_t status, uint32_t a, uint32_t b)
{
    if (!link_on || (uint8_t)(link_w - link_r) >= LINK_N) return;
    link_q[link_w % LINK_N] = status >> 4 | status << 8 | a << 16 | b << 24;
    __asm__ volatile("" ::: "memory");
    ++link_w;
}
VS_RARE void link_clock(void)                           /* a clock; the notes sounding end with it */
{
    ++link_n;
    link_wait = (int32_t)(m.step_q8 / 1536u);
    link_put(0xf8, 0, 0);
    for (unsigned t = 0; t < VS_TRACKS; ++t) if (link_held >> t & 1u) link_put(0x89, 36u + t, 0);
    link_held = 0;
}
VS_RARE void link_pattern(unsigned p) { link_pc = (uint8_t)p; link_put(0xc9, p, 0); }
VS_RARE void link_step(void)                            /* a step is due, its pattern chosen */
{
    if (tick & 1u) return;
    if (tick) while (link_n < 12u) link_clock();
    if (!link_run && !(tick & 63u)) {                   /* PLAY; a link made later joins every 4 bars */
        link_pattern(st.current);
        link_put(0xfa, 0, 0);
        link_run = 1;
    }
    link_n = 0;
    link_clock();
}
VS_RARE void link_block(void)                           /* once a block: Stop, the next pattern, the moves */
{
    if (!link_on || (uint8_t)(link_w - link_r) > LINK_N - 8u) return;     /* no room: these can wait, and must not be lost */
    if (link_run && !running) { link_run = 0; link_put(0xfc, 0, 0); }
    unsigned p = pattern_pending;
    if (p == 0xffu) {
        p = st.current;
        /* song: the next entry, once the last bar before it is half over */
        if (running && st.song_on && st.song_len && tick && ((tick - 1u) & 15u) >= 8u
            && song_bar + 1u >= st.song[song_pos].bars) {
            unsigned e = song_pos + 1u;
            if (e < st.song_len) p = st.song[e].pattern;
            else if (!st.song_stop) p = st.song[0].pattern;
        }
    }
    if (p != link_pc) link_pattern(p);
    unsigned x = perf_mask | (running ? lane_now & 7u : 0);
    x = (x & 7u) | (x >> 1 & 8u);                       /* SWARM, RELAPSE, RUPTURE, POSSESSED */
    for (unsigned i = 0; i < 4; ++i) if ((x ^ link_perf) >> i & 1u) link_put(0xb9, 102u + i, x >> i & 1u ? 127u : 0u);
    link_perf = (uint8_t)x;
    if (link_cue) { link_put(0xb9, 106, link_cue - 1u); link_cue = 0; }
}
VS_CTRL void vs_link_cue(unsigned v) { link_cue = (uint8_t)((v & 127u) + 1u); }
VS_CTRL void vs_link(int on)
{
    link_on = 0;
    __asm__ volatile("" ::: "memory");
    link_r = link_w; link_run = link_held = link_perf = 0; link_pc = 0xff; link_n = 12; link_wait = 0; link_cue = 0;
    __asm__ volatile("" ::: "memory");
    link_on = (uint8_t)on;
}
VS_AUDIO_CODE VS_CTRL unsigned vs_link_peek(uint32_t *out, unsigned max)
{
    unsigned n = (uint8_t)(link_w - link_r);
    if (n > max) n = max;
    for (unsigned i = 0; i < n; ++i) out[i] = link_q[(link_r + i) % LINK_N];
    return n;
}
VS_AUDIO_CODE void vs_link_done(unsigned n) { link_r = (uint8_t)(link_r + n); }

VS_RARE void voice_trigger(unsigned t, unsigned vel, int accent_step, unsigned note)
{
    hit_count[t] = (uint8_t)(hit_count[t] + 1u);
    if (!link_quiet) {
        if (link_held >> t & 1u) link_put(0x89, 36u + t, 0);
        link_put(0x99, 36u + t, vel);
        link_held |= (uint8_t)(1u << t);
    }
    struct vs_voice *v = &voice[t];
    const struct vs_coef *c = next_coef ? next_coef : &coef[t];
    next_coef = 0;
    if (c != &coef[t] && c != &held_coef[t]) {
        (void)copy32(&held_coef[t], c, sizeof *c);
        c = &held_coef[t];
    }
    v->vc = c;
    int32_t vn = (int32_t)vel * 132104;
    v->gain = Q24 - MULQ(c->accent, Q24 - vn, 24);
    v->drive_boost = accent_step ? 65536u + (uint32_t)(MULQ(c->accent, K_Q24(0.6), 24) >> 8) : 65536u;
    v->car = 0; v->mod = 0;
    v->amp = c->res ? c->hammer : Q30; v->penv = Q30; v->mod_env = Q30; v->nz_env = Q30;
    v->click = c->click; v->fade = Q30;
    v->fb1 = v->fb2 = 0;
    v->gate_left = c->gate;
    v->hold_left = c->hold;
    v->sub_ph = 0;
    v->note = (int)(note & 15u);
    v->pitch_mul = (uint32_t)(((uint64_t)STEP_MUL[note & 15u] * c->key_mul) >> 16);
    if (c->vary > 0) {
        int32_t r1 = white_s(&v->rng), r2 = white_s(&v->rng);
        v->pitch_mul = (uint32_t)(((uint64_t)v->pitch_mul * (uint32_t)(65536 + (MULQ(c->vary, MULQ(r1, K_Q24(0.12), 24), 24) >> 8))) >> 16);
        v->gain = MULQ(v->gain, Q24 - MULQ(c->vary, MULQ(iabs(r2), K_Q24(0.35), 24), 24), 24);
    }
    if (c->choke) {
        for (unsigned o = 0; o < VS_TRACKS; ++o)
            if (o != t && coef[o].choke == c->choke) voice[o].fade = FADE_Q30;
    }
    v->teeth = c->teeth;
    if (c->teeth) {
        /* TEETH: the hits after this one come by themselves, as a ratchet with a
         * gap (mostly 10-33 ms, now and then 60-245 ms), pitch and level of its
         * own each time. MUTE ends it. */
        static const uint8_t pitch[5] VS_AUDIO_DATA = { 64, 48, 96, 43, 72 };   /* /64 */
        uint32_t r = (uint32_t)white_s(&v->rng);
        v->pitch_mul = (v->pitch_mul >> 6) * pitch[(r >> 14) % 5u];
        v->ratchet_every = (r & 3u) ? 450 + (int)(r >> 4 & 1023u) : 2600 + (int)(r >> 4 & 8191u);
        v->ratchet_vel = 60 + (int)(r >> 18 & 63u);
        if (st.mute >> VS_TEETH_T) v->ratchet_left = 0;
    }
}

/* Where one pattern's sound cuts to the next, what is still ringing would jump:
 * a click. So the jump is taken out of the mix and let back in over a few ms. */
static uint8_t seam_new; static int32_t seam[2], seam_last[2], bus_last[2];   /* bus_last: into the master's TONE */
VS_RARE void seam_run(int32_t *o, unsigned n)
{
    for (unsigned s = 0; s < 2; ++s, ++o) {
        int32_t c = seam_new ? seam_last[s] - o[0] : seam[s];
        if (c) VS_NO_UNROLL for (unsigned k = 0; k < n; ++k) { o[2 * k] = clampi32(o[2 * k] + c, -8388607, 8388607); c = c * 127 / 128; }
        seam[s] = c; seam_last[s] = o[2 * (n - 1u)];
    }
    seam_new = 0;
}
/* The pattern has changed: its sound comes in whole. A note with locks keeps them till the next. */
VS_RARE void kit_flip(void)
{
    if (kit_ready != st.current) return;                    /* nothing new, or not worked out yet: a moment later, then */
    if (copy32(coef, next_coefs, sizeof coef) | copy32(&m, &next_m, sizeof m)) seam_new = 1;
    kit_now = kit_ready; kit_ready = 0xff;
}

/* A single hit: no roll, except TEETH's own phrase of 45 */
VS_RARE void roll_none(struct vs_voice *v) { v->ratchet_left = v->teeth ? 44 : 0; v->ratchet_count = v->ratchet_every; }

VS_RARE void step_tick(void)
{
    struct vs_pattern *p;
    step_hits = 0;
    if (st.song_on && st.song_len && tick && (tick & 15u) == 0) {   /* song: a bar has ended */
        if (song_pos >= st.song_len) song_pos = 0;
        if (++song_bar >= st.song[song_pos].bars) {
            song_bar = 0;
            if (++song_pos >= st.song_len) {
                song_pos = 0;
                if (st.song_stop) { running = 0; stop_fading = 1; return; }   /* the end */
            }
            pattern_pending = st.song[song_pos].pattern;
        }
    }
    if (pattern_pending != 0xff && (tick & 15u) == 0) {
        st.current = pattern_pending; pattern_pending = 0xff;
        kit_flip();
    }
    if (link_on) link_step();
    p = &st.pattern[st.current];
    unsigned b = tick & 15u, perf = 0;       /* the punch-in lane joins the held keys */
    for (unsigned e = 0; e < 3; ++e) perf |= (st.punch[st.current][e * 2 + (b >> 3)] >> (b & 7u) & 1u) << e;
    lane_now = perf | b << 4;
    perf |= perf_mask;
    if ((perf & VS_PERF_STUTTER) && !stutter_on) {
        stutter_on = 1; stutter_tick = tick;
        for (unsigned back = 0; back < 4 && tick >= back; ++back) {   /* a step with hits in it */
            unsigned hits = 0;
            for (unsigned t = 0; t < VS_TRACKS; ++t) {
                unsigned len = p->length[t]; if (!len || len > VS_MAX_STEPS) len = 16;
                hits |= p->steps[t][(tick - back) % len] & VS_STEP_ON;
            }
            if (hits) { stutter_tick = tick - back; break; }
        }
    }
    if (!(perf & VS_PERF_STUTTER)) stutter_on = 0;
    uint32_t at = stutter_on ? stutter_tick : tick;
    if (perf & VS_PERF_POSSESS) {
        if (!poss_on) { poss_on = 1; poss_base = stutter_on ? stutter_tick : tick; poss_i = 0; poss_pass = 0; poss_rev = 0; }
        unsigned w = poss_w[poss_pass & 7u];
        at = poss_base + (poss_rev ? w - 1u - poss_i : poss_i);
        if (++poss_i >= w) {                        /* a pass done: creep on, breathe, maybe turn round */
            poss_i = 0; ++poss_pass; ++poss_base;
            poss_rev = (white() & 0x300000) == 0;
        }
        stutter_on = 1;                             /* locks and the rest treat it as a repeat */
    } else if (poss_on) { poss_on = 0; if (!(perf & VS_PERF_STUTTER)) stutter_on = 0; }
    /* GLITCH on a repeat: now and then a dropout, a 1/32 roll, or a semitone slip */
    uint32_t gl = (stutter_on && (perf & VS_PERF_GLITCH)) ? (uint32_t)white() >> 8 : 0;
    if ((gl & 0x8007u) == 0x8000u) return;
    uint32_t slip = (gl >> 5 & 15u) == 1u ? 61858u : ((gl >> 5 & 15u) == 2u ? 69433u : 65536u);
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        unsigned len = p->length[t]; if (!len || len > VS_MAX_STEPS) len = 16;
        unsigned pos = (unsigned)(at % len);
        pos_view[t] = (uint8_t)pos;
        uint8_t s = p->steps[t][pos];
        if (skip_valid[t] && skip_tick[t] == tick) { skip_valid[t] = 0; continue; }
        if (!(s & VS_STEP_ON) || (st.mute >> t & 1u)) continue;
        int acc = (s & VS_STEP_ACCENT) != 0;
        unsigned vel = acc ? 127 : 96;
        int n = (int)((s >> 2) & 3u) + 1;
        if (((perf & VS_PERF_FILL) || (gl >> 9 & 7u) == 1u) && n < 4) n = n * 2 > 4 ? 4 : n * 2;
        if (!stutter_on && lock_buf[t] >= 0 && lock_tick[t] == tick && lock_pat[t] == st.current)
            next_coef = &lock_coef[lock_buf[t]];
        voice_trigger(t, vel, acc, s >> 4);
        step_hits |= (uint8_t)(1u << t);
        struct vs_voice *v = &voice[t];
        v->pitch_mul = (uint32_t)(((uint64_t)v->pitch_mul * slip) >> 16);
        if (n > 1) {
            v->ratchet_left = n - 1;
            v->ratchet_every = current_step_len / n;
            v->ratchet_count = v->ratchet_every;
            v->ratchet_vel = (int)vel;
        } else roll_none(v);
    }
}

/* After STOP: everything fades in ~0.1 s, then voices and FX tails are cleared
 * so nothing (delay feedback included) keeps ringing. */
VS_RARE void silence_all(void)
{
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        struct vs_voice *v = &voice[t];
        v->amp = v->nz_env = v->click = 0; v->ratchet_left = 0; v->hold_left = 0;
        v->ic1 = v->ic2 = 0; v->dc_x = v->dc_y = 0;
        v->ring = 0; v->ring_pk = 0;
    }
    for (unsigned z = 0; z < 2; ++z)
        for (unsigned k = 0; k < 4; ++k) res_lp[z][k] = 0;
    { int16_t *b = res_buf[0]; for (unsigned i = 0; i < sizeof res_buf / 2u; ++i) b[i] = 0; }
    shat_w = 0;                                     /* a piece still held repeats nothing */
    for (unsigned i = 0; i < sizeof rum_buf / 2u; ++i) rum_buf[i] = 0;
    rum_acc = rum_in = rum_lp = rum_y = rum_p = lane_env = lane_low = 0;
    for (unsigned i = 0; i < DLY_SIZE; ++i) { dly_l[i] = 0; dly_r[i] = 0; }
    for (unsigned i = 0; i < CHO_SIZE; ++i) cho_buf[i] = 0;
    for (unsigned ch = 0; ch < 2; ++ch) for (unsigned k = 0; k < 4; ++k) comb_lp[ch][k] = 0;
    for (unsigned i = 0; i < sizeof comb_buf / 2u; ++i) comb_buf[i] = 0;
    for (unsigned i = 0; i < sizeof ap_buf / 2u; ++i) ap_buf[i] = 0;
    dly_lp_l = dly_lp_r = 0; dly_acc_l = dly_acc_r = 0; dly_phase = 0; gate_env = 0; duck_env = 0;
    rv_held = rv_yl = rv_yr = rv_pl = rv_pr = 0; rv_phase = 0;
    master_lp_l = master_lp_r = mdc_xl = mdc_yl = mdc_xr = mdc_yr = 0;
    stop_fading = 0; stop_gain = Q30;
    fx_cho_left = fx_dly_left = fx_rv_left = master_left = 0;
}

VS_RARE void drain_ring(struct vs_ring *r)
{
    if (r->tail != r->head && stop_fading) silence_all();   /* a pad hit ends the fade */
    while (r->tail != r->head) {
        uint8_t i = r->tail;
        unsigned t = r->track[i] & 7u, vel = r->vel[i];
        link_quiet = r == &ring_midi;                   /* nothing that came in goes out */
        voice_trigger(t, vel, vel >= 120, r->track[i] >> 3);
        link_quiet = 0;
        roll_none(&voice[t]);
        r->tail = (uint8_t)((i + 1) & 63);
    }
}

/* square-law 8-bit -> Q24: round((q / 127)^2 * Q24), signed. Exact for every
 * code dly_enc writes (tools/gen_tables.py checks it); a table cost 1 KB of RAM. */
VS_INLINE int32_t dly_dec(int8_t q)
{
    uint32_t a = (uint32_t)(q < 0 ? -q : q), n = a * a;
    int32_t v = (int32_t)(n * 1040u + ((n * 49669u + 131072u) >> 18));
    return q < 0 ? -v : v;
}
VS_INLINE int8_t dly_enc(int32_t x)                 /* Q24 -> square-law 8-bit */
{
    int32_t a = iabs(x); if (a > Q24) a = Q24;
    int32_t q = (int32_t)(((int64_t)root(a) * 127 + (Q24 >> 1)) >> 24);
    return (int8_t)(x < 0 ? -q : q);
}

#define ENV_FLOOR 107374        /* 0.0001 in Q30 */
#define CLICK_FLOOR 1678        /* 0.0001 in Q24 */

/* The voices render a run of up to SEG samples at a time, one voice after the
 * other, into these mix buses; the effects and the master bus then go through
 * the run sample by sample. A run never crosses an event (a sequencer step, a
 * ratchet repeat, the end of the stop fade), so every voice sees exactly the
 * state it would see rendering one sample at a time. */
#define SEG 32u
#define VS_LOW_A K_Q24(0.0184)                     /* 130 Hz */
#define FADEN_Q30 914615286     /* FADE_Q30 ^ SEG; the coefficients hold their decays ^ SEG too */
_Static_assert(SEG == 32u, "the decays over a run are precomputed for 32 samples");
/* Per-sample step of a straight line from s to e over len samples */
VS_INLINE int32_t ramp(int32_t s, int32_t e, unsigned len)
{
    return len == SEG ? (e - s) / (int32_t)SEG : (e - s) / (int32_t)len;
}
/* the same for phase increments (0..2^32) */
VS_INLINE int32_t uramp(uint32_t s, uint32_t e, unsigned len)
{
    int64_t d = (int64_t)e - (int64_t)s;
    return (int32_t)(len == SEG ? d / (int64_t)SEG : d / (int64_t)len);
}
/* Phase increment at pitch envelope pe (Q30) */
VS_INLINE uint32_t pitch_inc(int32_t pe, int32_t snap, uint32_t pamt, uint32_t freq_inc, uint32_t pitch_mul)
{
    if (snap) {                                         /* SNAP: faster initial drop */
        int32_t pe3 = MULQ(MULQ(pe, pe, 30), pe, 30);
        pe += MULQ(snap, pe3 - pe, 24);
    }
    /* pe >= 0 and pamt < 2^23, so mul fits 32 bits */
    uint32_t mul = 65536u + (uint32_t)(((uint64_t)pamt * (uint32_t)pe) >> 30);
    uint64_t inc64 = ((((uint64_t)freq_inc * mul) >> 16) * pitch_mul) >> 16;
    return inc64 > 0x7fffffffu ? 0x7fffffffu : (uint32_t)inc64;
}
static uint8_t live[SEG];                         /* the sample has signal: keeps the master bus awake */
static int32_t bus_l[SEG], bus_r[SEG], bus_cho[SEG], bus_dly[SEG], bus_vrb[SEG];
static int32_t bus_duck[SEG];                     /* KICK's duck envelope as the other tracks see it */
static int32_t act_peak[VS_TRACKS];
/* KICK's own lane, on while its DUCK is up: past the master's dirt, over a mix
 * that steps back for it (DUCK). In the lane SUB is an octave above the
 * body (BOOM), CHORUS is RUMBLE and PAN is LOW. With INDEX, NOISE and DRIVE
 * at 0 it is a sine with a short drop, as in an 808. */
VS_RARE void lane_run(const struct vs_coef *c, unsigned len)
{
    int32_t env = lane_env;
    for (unsigned i = 0; i < len; ++i) {
        int32_t k = 4 * bus_kick[i], a = iabs(k >> 1);
        if (a > Q24) a = Q24;
        env = a > env ? a : MULQ(env, VS_DUCK_REL_Q30, 30);
        const int32_t g = Q24 - MULQ(c->duck, env, 24);
        rum_acc += k >> 5;
        if (++rum_ph == 16u) {
            rum_ph = 0; rum_in += MULQ(rum_acc - rum_in, K_Q24(0.30), 24); rum_acc = 0;
            int16_t *b = rum_buf; int32_t o = 0;
            for (unsigned j = 0; j < 3; ++j) {
                const int32_t x = (int32_t)b[rum_i[j]] * 2048;
                o += x;
                b[rum_i[j]] = (int16_t)clampi32(shr_tz((rum_in >> 1) - MULQ(x, K_Q24(0.62), 24), 11), -32767, 32767);
                b += rum_n[j];
                if (++rum_i[j] == rum_n[j]) rum_i[j] = 0;
            }
            rum_lp += MULQ(o - rum_lp, K_Q24(0.28), 24);
            rum_p = rum_y; rum_y = soft_i(2 * rum_lp);
        }
        if (c->rumble)
            k += MULQ(MULQ(rum_p + ((rum_y - rum_p) >> 4) * (int32_t)rum_ph, Q24 - MULQ(K_Q24(0.9), env, 24), 24), c->rumble, 24);
        bus_l[i] = MULQ(bus_l[i], g, 24) + k; bus_r[i] = MULQ(bus_r[i], g, 24) + k;
        if (iabs(k) > QUIET) live[i] = 1;
    }
    lane_env = env;
}

/* m^n, Q30 */
VS_INLINE int32_t pow_q30(uint32_t mul, unsigned n)
{
    int32_t y = Q30 - 1, x = (int32_t)mul;
    for (; n; n >>= 1) { if (n & 1u) y = MULQ(y, x, 30); x = MULQ(x, x, 30); }
    return y;
}
/* Struck metal: the hammer in xb goes into four combs side by side, and what
 * rings out of them (with STRIKE of the hammer itself) replaces it. BEND
 * starts the metal sharp and lets it sag, with the hammer's pitch envelope;
 * a choke or GATE damps it as a hand would. */
VS_SHARED void res_run(unsigned z, struct vs_voice *v, const struct vs_coef *c, int32_t *xb, unsigned n)
{
    static int32_t acc[SEG];
    /* pitch against TUNE, Q16, and its inverse; past 32 times the notes are out of any comb's range */
    uint64_t pm64 = ((uint64_t)v->pitch_mul * (65536u + (uint32_t)(((uint64_t)c->pamt_q16 * (uint32_t)v->penv) >> 30))) >> 16;
    const uint32_t inv = 0xffffffffu / (pm64 > (32u << 16) ? 32u << 16 : (uint32_t)pm64);
    const int32_t damp = c->rdamp;
    int16_t *b = res_buf[z];
    VS_NO_UNROLL
    for (unsigned k = 0; k < n; ++k) acc[k] = 0;
    VS_NO_UNROLL
    for (unsigned j = 0; j < 4; ++j) {
        const int64_t want = (int64_t)(((uint64_t)c->rlen[j] * inv) >> 16) - c->rcomp;
        const int rn = res_n[j];
        const int32_t to = want < (2 << 12) ? 2 << 12 : (want > ((rn - 2) << 12) ? (rn - 2) << 12 : (int32_t)want);
        int32_t len = res_len[z][j], lp = res_lp[z][j];
        if (!len) len = to;
        const int32_t dl = (to - len) / (int32_t)n;
        int32_t g = pow_q30(c->ring_mul, (unsigned)to >> 12);
        if (v->fade != Q30) g >>= 2;
        int w = res_w[z][j];
        VS_NO_UNROLL
        for (unsigned k = 0; k < n; ++k) {
            const int f = len & 4095;
            int i = w - (len >> 12); if (i < 0) i += rn;
            int i1 = i ? i - 1 : rn - 1;
            const int32_t o = ((b[i] * (4096 - f) + b[i1] * f) >> 12) * 2048;
            lp = o + MULQ(lp - o, damp, 24);
            b[w] = (int16_t)clampi32(shr_tz((xb[k] >> 1) - MULQ(lp, g, 30), 11), -32767, 32767);
            acc[k] += o >> 1;
            if (++w == rn) w = 0;
            len += dl;
        }
        res_len[z][j] = to; res_lp[z][j] = lp; res_w[z][j] = w; b += rn;
    }
    const int32_t strike = c->strike;
    int32_t pk = 0;
    VS_NO_UNROLL
    for (unsigned k = 0; k < n; ++k) {
        const int32_t a = iabs(acc[k]);
        if (a > pk) pk = a;
        xb[k] = soft_i(acc[k]) + MULQ(xb[k], strike, 24);
    }
    /* a comb can hold a click for a whole pass before it comes round again */
    if (pk > QUIET || v->amp || v->nz_env || v->click) v->ring = 2 * RES_N; else v->ring = v->ring > (int)n ? v->ring - (int)n : 0;
    v->ring_pk = pk > v->ring_pk ? pk : v->ring_pk - (v->ring_pk >> 5);
}

/* One voice over `len` samples, added into the buses. Everything that stays
 * constant over the run is worked out once, and math that cannot change the
 * result (a multiply by zero or by exactly 1.0) is skipped: the output is the
 * same, bit for bit, as rendering the samples one at a time. */
VS_SHARED void voice_run(unsigned t, unsigned len, int blast)
{
    /* Scratch for one voice's run. Each pass below keeps only its own few
     * variables live, so they stay in registers instead of the stack. */
    static int32_t xb[SEG];                         /* the voice so far */
    static int32_t b_ring[SEG], b_clk[SEG];         /* the carrier (RING noise), CLICK */
    struct vs_voice *v = &voice[t];
    const struct vs_coef *c = v->vc ? v->vc : &coef[t];
    int32_t amp = v->amp, nz_env = v->nz_env, click = v->click;
    unsigned i = 0, n;
    if (amp < ENV_FLOOR && nz_env < ENV_FLOOR && iabs(click) < CLICK_FLOOR
        && !v->ring) {
        v->amp = v->nz_env = v->click = 0;                  /* silent */
        goto done;
    }
    const uint32_t pitch_mul = v->pitch_mul, freq_inc = c->freq_inc;
    const uint64_t inc0_64 = ((uint64_t)freq_inc * pitch_mul) >> 16;    /* the pitch once P.DEC has ended */
    const uint32_t inc0 = inc0_64 > 0x7fffffffu ? 0x7fffffffu : (uint32_t)inc0_64;
    const int lane = t == 0 && c->duck != 0;
    const int fm = v->mod_env != 0 && c->index != 0;
    const int32_t index = c->index, sub = c->sub, noise = c->noise;
    /* Control rate: envelopes, pitch and gain are computed exactly at the
     * start and end of the run (32 samples, 0.73 ms) and go in straight
     * lines in between. Only CLICK, the fastest decay, stays per sample. */
    int32_t a_s = amp, i_s = 0, s_s = 0, q_s = 0, g_s, a_e, i_e = 0, s_e = 0, q_e = 0, g_e;
    uint32_t inc_s = inc0, inc_e = inc0;
    const int noisy = (nz_env != 0 && noise != 0) || click != 0;
    {   /* 1a */
        const int32_t snap = c->snap, punch = c->punch, duck = t != 0 ? c->duck : 0;
        const uint32_t pamt = c->pamt_q16;
        const int32_t gbase = MULQ(MULQ(c->level, v->gain, 24), K_Q24(0.42), 24);
        int32_t penv = v->penv, mod_env = v->mod_env, fade = v->fade;
        int gate_left = v->gate_left, hold_left = v->hold_left;
        const int32_t pe_s = penv;
        int32_t peak = act_peak[t], a = amp > nz_env ? amp : nz_env;
        if (v->ring) { int32_t q = v->ring_pk > Q24 ? Q30 : v->ring_pk << 6; if (q > a) a = q; }
        if (a > peak) peak = a;                         /* the envelopes only fall */
        act_peak[t] = peak;
        if (fm) i_s = MULQ(index, mod_env >> 6, 24);
        if (sub) s_s = MULQ(amp, sub, 24);
        if (nz_env && noise) q_s = MULQ(nz_env, noise, 24);
        if (len == SEG && hold_left == 0 && (gate_left == 0 || gate_left > (int)SEG)) {
            if (gate_left) gate_left -= SEG;
            amp = MULQ(amp, c->amulN, 30);
            if (nz_env) nz_env = MULQ(nz_env, c->nzmulN, 30);
            if (fade != Q30) { amp = MULQ(amp, FADEN_Q30, 30); nz_env = MULQ(nz_env, FADEN_Q30, 30); }
            if (mod_env) mod_env = MULQ(mod_env, c->fmmulN, 30);
            if (penv) penv = MULQ(penv, c->pmulN, 30);
        } else {
            const uint32_t pmul = c->pmul, amul = c->amul, fmmul = c->fmmul, nzmul = c->nzmul;
            VS_NO_UNROLL
            for (unsigned k = 0; k < len; ++k) {
                if (penv) penv = MULQ(penv, pmul, 30);
                if (gate_left > 0 && --gate_left == 0) fade = FADE_Q30;
                if (mod_env) mod_env = MULQ(mod_env, fmmul, 30);
                if (hold_left > 0) --hold_left;         /* HOLD */
                else amp = MULQ(amp, amul, 30);
                if (nz_env) nz_env = MULQ(nz_env, nzmul, 30);
                if (fade != Q30) { amp = MULQ(amp, fade, 30); nz_env = MULQ(nz_env, fade, 30); }
            }
        }
        a_e = amp;
        if (fm) i_e = MULQ(index, mod_env >> 6, 24);
        if (sub) s_e = MULQ(amp, sub, 24);
        if (q_s) q_e = MULQ(nz_env, noise, 24);
        if (pe_s) {
            inc_s = pitch_inc(pe_s, snap, pamt, freq_inc, pitch_mul);
            inc_e = pitch_inc(penv, snap, pamt, freq_inc, pitch_mul);
        }
        /* level, PUNCH and DUCK (a multiply by 1.0 is skipped) */
        g_s = g_e = gbase;
        if (punch) {
            if (pe_s >> 6) g_s = MULQ(g_s, Q24 + MULQ(punch, pe_s >> 6, 24), 24);
            if (penv >> 6) g_e = MULQ(g_e, Q24 + MULQ(punch, penv >> 6, 24), 24);
        }
        if (duck) {
            if (bus_duck[0] >> 6) g_s = MULQ(g_s, Q24 - MULQ(duck, bus_duck[0] >> 6, 24), 24);
            if (bus_duck[len - 1] >> 6) g_e = MULQ(g_e, Q24 - MULQ(duck, bus_duck[len - 1] >> 6, 24), 24);
        }
        if (t == 0) {                                   /* KICK's duck envelope, from its line */
            const int32_t da = ramp(a_s, a_e, len);
            int32_t ak = a_s;
            for (unsigned k = 0; k < len; ++k, ak += da) {
                if (ak > duck_env) duck_env = ak; else duck_env = MULQ(duck_env, VS_DUCK_REL_Q30, 30);
                bus_duck[k] = duck_env;
                if (ak <= 0) duck_env = MULQ(duck_env, VS_DUCK_REL_Q30, 30);
            }
        }
        v->amp = amp; v->nz_env = nz_env;
        v->penv = penv; v->mod_env = mod_env; v->fade = fade;
        v->gate_left = gate_left; v->hold_left = hold_left;
    }
    n = i = len;
    {   /* 1b: the FM operator pair and SUB */
        const int32_t fdbk = c->fdbk;
        const int ring = c->nz_type == VS_N_RING && noisy;
        const uint32_t ratio = c->ratio_q16;
        uint32_t inc = inc_s, mod_step = (uint32_t)(((uint64_t)inc_s * ratio) >> 16);
        const uint32_t mod_e = (uint32_t)(((uint64_t)inc_e * ratio) >> 16);
        const int32_t dinc = uramp(inc_s, inc_e, len), dms = uramp(mod_step, mod_e, len);
        const int32_t da = ramp(a_s, a_e, len), di = ramp(i_s, i_e, len), ds = ramp(s_s, s_e, len);
        uint32_t car_ph = v->car, mod_ph = v->mod, sub_ph = v->sub_ph;
        int32_t fb1 = v->fb1, fb2 = v->fb2;
        if (fm) {                                       /* the modulator: phase offsets into xb */
            int32_t ik = i_s;
            for (unsigned k = 0; k < n; ++k) {
                int32_t fb = fdbk ? MULQ((fb1 >> 1) + (fb2 >> 1), fdbk, 24) : 0;   /* turns, Q24 */
                int32_t mo = lut_sin(mod_ph + ((uint32_t)fb << 8));
                fb2 = fb1; fb1 = mo;
                mod_ph += mod_step; mod_step += (uint32_t)dms;
                xb[k] = (int32_t)((uint32_t)MULQ(mo, ik, 24) << 8);   /* turns, Q24 -> phase */
                ik += di;
            }
        } else mod_ph += mod_step * n;                  /* no FM: only its phase moves on */
        {
            int32_t ak = a_s, sk = s_s;
            for (unsigned k = 0; k < n; ++k) {
                const uint32_t cph = car_ph + (fm ? (uint32_t)xb[k] : 0u);
                int32_t car = lut_sin(cph);
                car_ph += inc;
                if (ring) b_ring[k] = car;
                int32_t x = MULQ(car, ak, 30);
                if (sub) {
                    sub_ph += lane ? inc << 1 : inc >> 1;
                    const int32_t sb = MULQ(lut_sin(sub_ph), sk, 30);
                    x += sb;
                    sk += ds;
                }
                xb[k] = x;
                inc += (uint32_t)dinc; ak += da;
            }
        }
        v->car = car_ph; v->mod = mod_ph; v->sub_ph = sub_ph; v->fb1 = fb1; v->fb2 = fb2;
    }
    if (noisy) {   /* 1c: noise and CLICK (skipped while both are silent) */
        const int nz_type = c->nz_type, nz_hp = c->nz_hp;
        const uint32_t nz_a = c->nz_a;
        const int32_t dq = ramp(q_s, q_e, len);
        int32_t qk = q_s;
        uint32_t rng = v->rng;
        int32_t nz_lp = v->nz_lp;
        const int clk = click != 0;                     /* this run has CLICK */
        if (clk) {
            for (unsigned k = 0; k < n; ++k) { b_clk[k] = click; click = MULQ(click, VS_CLICK_MUL_Q30, 30); }
            v->click = click;
        }
        if (nz_type == VS_N_METAL) {
            uint32_t ph[6], step[6];
            for (unsigned k = 0; k < 6; ++k) {
                ph[k] = v->metal[k];
                step[k] = (uint32_t)(((uint64_t)c->metal_inc[k] * pitch_mul) >> 16);
            }
            for (unsigned k = 0; k < n; ++k) {
                int sum = 0;
                for (unsigned j = 0; j < 6; ++j) { ph[j] += step[j]; sum += (ph[j] >> 31) ? 1 : -1; }
                int32_t src = sum * 2796203;                 /* sum / 6 */
                nz_lp += MULQ(src - nz_lp, nz_a, 30);
                if (qk) xb[k] += MULQ(nz_hp ? src - nz_lp : nz_lp, qk, 30);
                qk += dq;
                if (clk) xb[k] += MULQ(white_s(&rng), b_clk[k], 24);
            }
            for (unsigned k = 0; k < 6; ++k) v->metal[k] = ph[k];
        } else {
            const int ring = nz_type == VS_N_RING;
            for (unsigned k = 0; k < n; ++k) {
                int32_t w = white_s(&rng), src = w;
                if (ring) src = MULQ(MULQ(w, b_ring[k], 24), K_Q24(1.5), 24);
                nz_lp += MULQ(src - nz_lp, nz_a, 30);
                if (qk) xb[k] += MULQ(nz_hp ? src - nz_lp : nz_lp, qk, 30);
                qk += dq;
                if (clk) xb[k] += MULQ(w, b_clk[k], 24);
            }
        }
        v->rng = rng; v->nz_lp = nz_lp;
    }
    if (c->res) res_run(t == VS_METAL_T ? 0 : 1, v, c, xb, n);
    if (lane) for (unsigned k = 0; k < n; ++k) b_low[k] = MULQ(xb[k], c->low, 24);
    if (c->d.mix)   /* 2: dirt (DRIVE, TYPE, SHAPE, BIAS, MIX) */
        dirt_run(&c->d, xb, n, (int32_t)(((int64_t)c->d.drive_q16 * (blast ? v->drive_boost * 3u : v->drive_boost)) >> 16));
    if (c->d.hold > 1 || c->d.shift) {   /* GRIT: BITS and RATE */
        int crush_n = v->crush_n; int32_t crush_v = v->crush_v;
        const int hold = c->d.hold, shift = c->d.shift;
        for (unsigned k = 0; k < n; ++k) {
            if (--crush_n <= 0) { crush_n = hold; crush_v = quantize(xb[k], shift); }
            xb[k] = crush_v;
        }
        v->crush_n = crush_n; v->crush_v = crush_v;
    }
    if (lane) {   /* the lows as they were before all that, at LOW, in place of what it made of them */
        int32_t lo = lane_low;
        for (unsigned k = 0; k < n; ++k) {
            lo += MULQ(b_low[k] - xb[k] - lo, VS_LOW_A, 24);
            xb[k] += lo;
        }
        lane_low = lo;
    }
    {   /* 3: TONE + RES, DC blocker, level and pan, into the buses */
        const int32_t a1 = c->svf_a1, a2 = c->svf_a2, a3 = c->svf_a3;
        const int32_t pan_l = c->pan_l, pan_r = c->pan_r, cho = c->cho, dly = c->dly, vrb = c->vrb;
        const int centre = pan_l == pan_r;                  /* PAN in the middle: one multiply for both sides */
        int32_t ic1 = v->ic1, ic2 = v->ic2, dc_x = v->dc_x, dc_y = v->dc_y;
        const int32_t dg = ramp(g_s, g_e, len);
        int32_t gk = g_s;
        for (unsigned k = 0; k < n; ++k) {
            int32_t x = xb[k];
            int32_t v3 = x - ic2;
            int32_t v1 = MULQ(a1, ic1, 28) + MULQ(a2, v3, 28);
            int32_t v2 = ic2 + MULQ(a2, ic1, 28) + MULQ(a3, v3, 28);
            ic1 = 2 * v1 - ic1;
            ic2 = 2 * v2 - ic2;
            x = v2;
            int32_t y = x - dc_x + MULQ(dc_y, K_Q30(0.999), 30);   /* rectifiers and fuzz leave offset */
            dc_x = x; dc_y = y;
            xb[k] = MULQ(y, gk, 24); gk += dg;
        }
        v->ic1 = ic1; v->ic2 = ic2; v->dc_x = dc_x; v->dc_y = dc_y;
        if (shat_on >> t & 1u) {                            /* SHATTER has it: the first pass is heard, the rest is its own */
            for (unsigned k = 0; k < n; ++k) shat_in[k] += xb[k];
            if (shat_n) goto done;
        }
        /* into the buses, one loop each so few pointers are live at once */
        if (lane) for (unsigned k = 0; k < n; ++k) bus_kick[k] += xb[k];
        else if (centre) for (unsigned k = 0; k < n; ++k) { int32_t xl = MULQ(xb[k], pan_l, 24); bus_l[k] += xl; bus_r[k] += xl; }
        else for (unsigned k = 0; k < n; ++k) { bus_l[k] += MULQ(xb[k], pan_l, 24); bus_r[k] += MULQ(xb[k], pan_r, 24); }
        if (cho) for (unsigned k = 0; k < n; ++k) bus_cho[k] += MULQ(xb[k], cho, 24);
        if (dly) for (unsigned k = 0; k < n; ++k) bus_dly[k] += MULQ(xb[k], dly, 24);
        if (vrb) for (unsigned k = 0; k < n; ++k) bus_vrb[k] += MULQ(xb[k], vrb, 24);
    }
done:
    if (t == 0)                                         /* KICK silent: its duck envelope releases */
        for (; i < len; ++i) { bus_duck[i] = duck_env; duck_env = MULQ(duck_env, VS_DUCK_REL_Q30, 30); }
}

/* SHATTER, on every step while tracks are held: the first catches them (a
 * track with no hit of its own there is struck, so there is always something
 * to break); each one after plays the piece again, shorter (SIZE), coarser
 * (CRUSH), lower (DROP) and quieter (FADE). */
VS_RARE void shat_step(void)
{
    const uint8_t rq = shat_req;
    shat_t = shat_rd = 0; shat_hn = 0;
    if (rq != shat_on) {
        shat_on = rq; shat_n = shat_w = 0; shat_odd = 0;
        shat_rate = 32768u; shat_gain = Q24;
        for (unsigned t = 0; t < VS_TRACKS; ++t)
            if ((rq & ~step_hits) >> t & 1u) { voice_trigger(t, 110, 0, 0); roll_none(&voice[t]); }
        return;
    }
    if (shat_n < 255u) ++shat_n;
    const uint8_t *p = st.shatter[st.current];
    unsigned sz = (p[0] * 4u) >> 7, div = sz ? sz - 1u : (shat_n >= 8u ? 3u : shat_n >= 4u ? 2u : shat_n >= 2u ? 1u : 0u);
    shat_slice = (m.step_q8 >> 9) >> div;                   /* at half rate */
    while (shat_slice > SHAT_N) shat_slice >>= 1;           /* slow tempos: a step is longer than the buffer */
    int a = p[1] * (int)(shat_n < 8u ? shat_n : 8u) >> 3;
    shat_hold = 1 + (a * a >> 9);
    shat_shift = a ? 9 + ((a * 12 + 63) >> 7) : 0;          /* 16 bits down to 4 */
    if (shat_rate > 4096u) shat_rate -= shat_rate * p[2] >> 10;
    shat_gain -= MULQ(shat_gain, p[3] * 32768, 24);
}
/* ... and over a run: catch, or play the piece into the buses the way its
 * first track goes there (PAN and sends). */
VS_RARE void shat_run(unsigned len)
{
    if (!shat_n) {
        for (unsigned k = 0; k < len; ++k) {
            const int32_t x = shat_in[k] >> 1;
            if (shat_odd && shat_w < SHAT_N) shat_buf[shat_w++] = dly_enc(shat_held + x);
            shat_held = x; shat_odd ^= 1;
        }
    } else {
        unsigned t = 0; while (!(shat_on >> t & 1u)) ++t;
        const struct vs_coef *c = &coef[t];
        const unsigned end = shat_slice << 16;
        for (unsigned k = 0; k < len; ++k) {
            if (shat_t >= end) { shat_t = shat_rd = 0; shat_hn = 0; }
            if (--shat_hn <= 0) {
                const unsigned i = shat_rd >> 16;
                int32_t x = 0;
                if (i + 1u < shat_w) {
                    const int32_t q = dly_dec(shat_buf[i]);
                    x = q + MULQ(dly_dec(shat_buf[i + 1u]) - q, shat_rd & 0xffffu, 16);
                }
                shat_hn = shat_hold; shat_v = MULQ(quantize(x, shat_shift), shat_gain, 24);
            }
            shat_t += 32768u; shat_rd += shat_rate;
            const int32_t x = shat_v;
            bus_l[k] += MULQ(x, c->pan_l, 24); bus_r[k] += MULQ(x, c->pan_r, 24);
            bus_cho[k] += MULQ(x, c->cho, 24); bus_dly[k] += MULQ(x, c->dly, 24); bus_vrb[k] += MULQ(x, c->vrb, 24);
        }
    }
    for (unsigned k = 0; k < len; ++k) shat_in[k] = 0;
    if (!running && (shat_count -= (int)len) <= 0) { shat_count += (int)(m.step_q8 >> 8); shat_step(); }
}

/* Samples (1..max) the voices can render before the next event: a sequencer
 * step, a ratchet repeat, or the end of the stop fade. 0: an event is due now. */
VS_INLINE unsigned run_length(unsigned max)
{
    unsigned len = max;
    if (running) {
        if (countdown <= 1) return 0;
        if ((unsigned)countdown - 1u < len) len = (unsigned)countdown - 1u;
    }
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        const struct vs_voice *v = &voice[t];
        if (v->ratchet_left > 0) {
            if (v->ratchet_count <= 1) return 0;
            if ((unsigned)v->ratchet_count - 1u < len) len = (unsigned)v->ratchet_count - 1u;
        }
    }
    if (shat_on && !running && (unsigned)shat_count < len) len = (unsigned)shat_count;   /* its own steps, while stopped */
    if (stop_fading) {                                  /* end on the sample the fade ends */
        int32_t g = stop_gain;
        for (unsigned k = 1; k < len; ++k) {
            g = MULQ(g, VS_STOP_MUL_Q30, 30);
            if (g < (Q30 >> 11)) { len = k; break; }
        }
    }
    return len;
}

/* The effects and the master bus over one run of the buses: each effect goes
 * through the whole run before the next (its state stays in registers), in
 * the same order of operations per sample as before. */
#define fx_l bus_cho                              /* reverb, before its gate: the chorus and */
#define fx_r bus_dly                              /* delay are done with their buses by then */
VS_SHARED void fx_run(int32_t *out, unsigned len, int blast)
{
    for (unsigned i = 0; i < len; ++i) live[i] = (bus_l[i] | bus_r[i]) != 0;

    /* chorus: two modulated taps */
    for (unsigned i = 0; i < len; ++i) {
        if (bus_cho[i]) fx_cho_left = 2 * CHO_SIZE;
        if (fx_cho_left <= 0) continue;
        --fx_cho_left;
        cho_buf[cho_w] = (int16_t)clampi32(bus_cho[i] >> 10, -32767, 32767);
        cho_lfo += m.ch_rate;
        int32_t s1 = lut_sin(cho_lfo), s2 = lut_sin(cho_lfo + m.ch_width);
        uint32_t d1 = (220u << 16) + (uint32_t)MULQ(m.ch_depth_q16, (Q24 + s1) >> 1, 24);
        uint32_t d2 = (220u << 16) + (uint32_t)MULQ(m.ch_depth_q16, (Q24 + s2) >> 1, 24);
        uint32_t r1 = ((cho_w + CHO_SIZE) << 16) - d1, r2 = ((cho_w + CHO_SIZE) << 16) - d2;
        uint32_t i1 = r1 >> 16, i2 = r2 >> 16;
        int32_t f1 = (int32_t)(r1 & 0xffffu), f2 = (int32_t)(r2 & 0xffffu);
        int32_t a1 = cho_buf[i1 & (CHO_SIZE - 1)], b1 = cho_buf[(i1 + 1) & (CHO_SIZE - 1)];
        int32_t a2 = cho_buf[i2 & (CHO_SIZE - 1)], b2 = cho_buf[(i2 + 1) & (CHO_SIZE - 1)];
        int32_t cl = MULQ((a1 + (((b1 - a1) * f1) >> 16)) * 1024, m.ch_ret, 24);
        int32_t cr = MULQ((a2 + (((b2 - a2) * f2) >> 16)) * 1024, m.ch_ret, 24);
        cho_w = (cho_w + 1) & (CHO_SIZE - 1);
        bus_l[i] += cl; bus_r[i] += cr;
        live[i] |= (cl | cr) != 0;
    }

    /* ping-pong delay with dirty feedback */
    for (unsigned i = 0; i < len; ++i) {
        int32_t dly_in = bus_dly[i];
        if (dly_in) fx_dly_left = 2 * DLY_SPAN;
        if (fx_dly_left <= 0) continue;
        --fx_dly_left;
        int32_t diff = (int32_t)(m.dl_target_q16 - dly_cur);
        dly_cur += (uint32_t)(diff >> 11);
        /* read position in full-rate samples (Q16), mapped onto the 1/8-rate line */
        uint32_t wpos = ((dly_w * DLY_DECIM + dly_phase) << 16);
        uint32_t rp = (wpos - dly_cur) & ((DLY_SPAN << 16) - 1u);
        uint32_t pd = rp / DLY_DECIM;
        uint32_t k = pd >> 16; int32_t f = (int32_t)(pd & 0xffffu);
        int32_t l0 = dly_dec(dly_l[k & (DLY_SIZE - 1)]);
        int32_t l1 = dly_dec(dly_l[(k + 1) & (DLY_SIZE - 1)]);
        int32_t r0 = dly_dec(dly_r[k & (DLY_SIZE - 1)]);
        int32_t r1 = dly_dec(dly_r[(k + 1) & (DLY_SIZE - 1)]);
        int32_t dl = l0 + MULQ(l1 - l0, f, 16);
        int32_t dr = r0 + MULQ(r1 - r0, f, 16);
        dly_lp_l += MULQ(dr - dly_lp_l, m.dl_tone, 30);
        dly_lp_r += MULQ(dl - dly_lp_r, m.dl_tone, 30);
        int32_t wl = MULQ(soft(MULQ(dly_in + MULQ(dly_lp_l, m.dl_fdbk, 24), m.dl_dirt_q16, 16)), m.dl_dirt_inv, 24);
        int32_t wr = MULQ(soft(MULQ(MULQ(dly_lp_r, m.dl_fdbk, 24), m.dl_dirt_q16, 16)), m.dl_dirt_inv, 24);
        dly_acc_l += wl >> 3; dly_acc_r += wr >> 3;   /* average 8 samples */
        if (++dly_phase == DLY_DECIM) {
            dly_l[dly_w] = dly_enc(dly_acc_l);
            dly_r[dly_w] = dly_enc(dly_acc_r);
            dly_w = (dly_w + 1) & (DLY_SIZE - 1);
            dly_acc_l = dly_acc_r = 0; dly_phase = 0;
        }
        /* echoes arrive in bursts one delay-time apart: stay awake a full span */
        if (iabs(dl) > QUIET || iabs(dr) > QUIET) fx_dly_left = 2 * DLY_SPAN;
        bus_l[i] += dl; bus_r[i] += dr;
        live[i] |= (dl | dr) != 0;
    }

    /* reverb (comb + allpass network) with optional gate. While it is awake
     * it stays awake for at least fx_rv_left more samples, so each stretch
     * of that length runs one filter at a time. */
    for (unsigned i = 0; i < len; ) {
        if (bus_vrb[i]) fx_rv_left = 8 * 1400;
        if (fx_rv_left <= 0) { ++i; continue; }
        unsigned e = len - i < (unsigned)fx_rv_left ? len : i + (unsigned)fx_rv_left;
        /* the input, averaged in pairs: one reverb sample per two */
        const int ph0 = rv_phase;
        unsigned nh = 0;
        {   int ph = ph0; int32_t held = rv_held;
            for (unsigned j = i; j < e; ++j) {
                int32_t x = MULQ(bus_vrb[j], K_Q24(0.28), 24);
                if (ph) bus_duck[nh++] = (held >> 1) + (x >> 1); else held = x;
                ph ^= 1;
            }
            rv_phase = ph; rv_held = held;
        }
        int16_t *b = comb_buf, *ab = ap_buf;
        VS_NO_UNROLL
        for (unsigned ch = 0; ch < 2; ++ch) {
            int32_t *acc = ch ? fx_r : fx_l;
            for (unsigned j = 0; j < nh; ++j) acc[j] = 0;
            VS_NO_UNROLL
            for (unsigned k = 0; k < 4; ++k) {
                const unsigned clen = comb_len[k] + (ch ? SPREAD : 0);
                unsigned ci = comb_i[ch][k];
                int32_t lp = comb_lp[ch][k];
                const int32_t damp = m.rv_damp, fb = m.rv_fb;
                for (unsigned j = 0; j < nh; ) {
                    unsigned stop = j + (clen - ci) < nh ? j + (clen - ci) : nh;   /* up to the wrap */
                    for (; j < stop; ++j, ++ci) {
                        int32_t o = (int32_t)b[ci] * 2048;
                        lp = o + MULQ(lp - o, damp, 24);
                        b[ci] = (int16_t)clampi32(shr_tz(bus_duck[j] + MULQ(lp, fb, 24), 11), -32767, 32767);
                        acc[j] += o;
                    }
                    if (ci >= clen) ci = 0;
                }
                comb_i[ch][k] = ci; comb_lp[ch][k] = lp; b += clen;
            }
            VS_NO_UNROLL
            for (unsigned k = 0; k < 2; ++k) {
                const unsigned alen = ap_len[k] + (ch ? SPREAD : 0);
                unsigned ai = ap_i[ch][k];
                for (unsigned j = 0; j < nh; ) {
                    unsigned stop = j + (alen - ai) < nh ? j + (alen - ai) : nh;   /* up to the wrap */
                    for (; j < stop; ++j, ++ai) {
                        int32_t o = (int32_t)ab[ai] * 2048;
                        ab[ai] = (int16_t)clampi32(shr_tz(acc[j] + (o >> 1), 11), -32767, 32767);
                        acc[j] = o - acc[j];
                    }
                    if (ai >= alen) ai = 0;
                }
                ap_i[ch][k] = ai; ab += alen;
            }
        }
        int ph = ph0; unsigned q = 0;
        for (unsigned j = i; j < e; ++j) {
            int32_t vrb_in = bus_vrb[j];
            if (j > i && vrb_in) fx_rv_left = 8 * 1400;
            --fx_rv_left;
            /* back to the full rate: halfway between the last two outputs,
             * then the newest */
            int32_t rl, rr;
            if (ph) { rv_pl = rv_yl; rv_pr = rv_yr; rv_yl = fx_l[q]; rv_yr = fx_r[q]; ++q;
                      rl = (rv_pl >> 1) + (rv_yl >> 1); rr = (rv_pr >> 1) + (rv_yr >> 1); }
            else { rl = rv_yl; rr = rv_yr; }
            ph ^= 1;
            if (m.rv_gate_hold) {
                int32_t a = iabs(vrb_in);
                gate_env = a > gate_env ? a : MULQ(gate_env, K_Q30(0.999), 30);
                if (gate_env > K_Q24(0.004)) gate_timer = m.rv_gate_hold;
                else if (gate_timer > 0) --gate_timer;
                int32_t target = gate_timer > 0 ? Q24 : 0;
                gate_gain += MULQ(target - gate_gain, target > gate_gain ? K_Q24(0.05) : K_Q24(0.004), 24);
            } else gate_gain = Q24;
            rl = MULQ(MULQ(rl, m.rv_ret, 24), gate_gain, 24);
            rr = MULQ(MULQ(rr, m.rv_ret, 24), gate_gain, 24);
            if (iabs(rl) > QUIET || iabs(rr) > QUIET) fx_rv_left = fx_rv_left > 2048 ? fx_rv_left : 2048;
            bus_l[j] += rl; bus_r[j] += rr;
            live[j] |= (rl | rr) != 0;
        }
        i = e;
    }

    /* master bus. Its dirt keeps no state, so it can go over the whole run
     * first (a sample the bus then skips costs only time, and only if the
     * run has some signal). */
    if (m.d.mix) {
        unsigned any = 0;
        for (unsigned i = 0; i < len; ++i) any |= live[i];
        if (any || master_left > 0 || stop_fading) {
            int32_t g = (int32_t)(((int64_t)m.d.drive_q16 * (blast ? 4u * 65536u : 65536u)) >> 16);
            dirt_run(&m.d, bus_l, len, g);
            dirt_run(&m.d, bus_r, len, g);
        }
    }
    if (voice[0].vc && voice[0].vc->duck) lane_run(voice[0].vc, len);
    if (seam_new) {                                     /* TONE takes the jump whole, so seam_run can take it out whole */
        master_lp_l += quantize(bus_l[0], m.d.shift) - bus_last[0];
        master_lp_r += quantize(bus_r[0], m.d.shift) - bus_last[1];
    }
    bus_last[0] = quantize(bus_l[len - 1], m.d.shift); bus_last[1] = quantize(bus_r[len - 1], m.d.shift);
    for (unsigned i = 0; i < len; ++i) {
        if (live[i]) master_left = 8192;
        if (master_left <= 0 && !stop_fading) {          /* silent machine: skip the master bus */
            out[2 * i] = out[2 * i + 1] = 0;
            continue;
        }
        --master_left;
        int32_t L = quantize(bus_l[i], m.d.shift), R = quantize(bus_r[i], m.d.shift);
        master_lp_l += MULQ(L - master_lp_l, m.tone, 30);
        master_lp_r += MULQ(R - master_lp_r, m.tone, 30);
        L = master_lp_l; R = master_lp_r;
        int32_t yl = L - mdc_xl + MULQ(mdc_yl, K_Q30(0.9995), 30); mdc_xl = L; mdc_yl = yl;
        int32_t yr = R - mdc_xr + MULQ(mdc_yr, K_Q30(0.9995), 30); mdc_xr = R; mdc_yr = yr;
        L = soft_i(MULQ(yl, m.out, 24)); R = soft_i(MULQ(yr, m.out, 24));
        if (stop_fading) {
            stop_gain = MULQ(stop_gain, VS_STOP_MUL_Q30, 30);
            L = MULQ(L, stop_gain, 30); R = MULQ(R, stop_gain, 30);
            if (stop_gain < (Q30 >> 11)) silence_all();     /* about -66 dB; only ever a run's last sample */
        }
        out[2 * i]     = MULQ(L, 8200000, 24);
        out[2 * i + 1] = MULQ(R, 8200000, 24);

        int32_t pk = iabs(L) > iabs(R) ? iabs(L) : iabs(R);
        peak_hold = pk > peak_hold ? pk : MULQ(peak_hold, K_Q30(0.9999), 30);
    }
}

VS_AUDIO_CODE void vs_render(int32_t *out, unsigned frames)
{
    /* transport */
    int rq = run_request;
    if (rq >= 0) {
        run_request = -1;
        if (rq && !running) {
            running = 1; tick = 0; countdown = 0;
            if (st.song_on && st.song_len) {                /* song: from its start point */
                song_pos = song_from < st.song_len ? song_from : 0; song_bar = 0;
                st.current = (uint8_t)(st.song[song_pos].pattern % VS_PATTERNS); pattern_pending = 0xff;
            }
        }
        else if (!rq && running) { running = 0; stop_fading = 1; }
        else if (!rq) silence_all();   /* STOP while stopped: panic */
    }
    kit_flip();
    drain_ring(&ring_ui);
    drain_ring(&ring_midi);
    if (!shat_req) shat_on = 0;                     /* let go: the tracks are back at once */
    else if (!running && !shat_on) {                /* stopped: there is no step to wait for */
        if (stop_fading) silence_all();
        step_hits = 0; shat_count = (int)(m.step_q8 >> 8); shat_step();
    }
    /* MIDI clock: a grid pulse fires the step due (its swing still applies) */
    uint8_t g = clk_grid;
    clk_n = (uint8_t)(g - clk_base);
    if (g != clk_seen) {
        clk_seen = g; clk_idle = 0;
        if (running && (int8_t)(clk_n - (uint8_t)tick) > 0)
            countdown = 1 + ((tick & 1u) ? (int)(((m.step_q8 >> 8) * (uint32_t)m.swing_q16) >> 16) : 0);
    } else if (clk_idle < (1u << 30)) clk_idle += frames;
    int ext = clk_idle < 22050u;   /* pulses within half a second: follow them */
    int blast = ((perf_mask | vs_lane_now()) & VS_PERF_BLAST) != 0;
    for (unsigned t = 0; t < VS_TRACKS; ++t) act_peak[t] = 0;

    for (unsigned n = 0; n < frames; ) {
        unsigned len = run_length(frames - n < SEG ? frames - n : SEG);
        for (unsigned i = 0; i < (len ? len : 1u); ++i) {
            bus_kick[i] = bus_l[i] = bus_r[i] = bus_cho[i] = bus_dly[i] = bus_vrb[i] = 0;
        }
        if (len) {
            /* no event in the next len samples: each voice renders them in one go */
            if (running) countdown -= (int)len;
            for (unsigned t = 0; t < VS_TRACKS; ++t) {
                struct vs_voice *v = &voice[t];
                if (v->ratchet_left > 0) v->ratchet_count -= (int)len;
                if (t == 0 || v->amp || v->nz_env || v->click || v->ring) voice_run(t, len, blast);
            }
        } else {
            /* an event is due: this one sample goes exactly as the events fall */
            len = 1;
            if (running) {
                if (--countdown <= 0 && ext && (int8_t)(clk_n - (uint8_t)tick) <= 0) countdown = 16;   /* wait for the clock */
                else if (countdown <= 0) {
                    int odd = (int)(tick & 1u);
                    int64_t sw = 65536 + (odd ? -m.swing_q16 : m.swing_q16);
                    current_step_len = (int)(((int64_t)m.step_q8 * sw) >> 24);
                    if (current_step_len < 32) current_step_len = 32;
                    countdown = current_step_len;
                    step_tick();
                    if (shat_req) shat_step();
                    ++tick;
                }
            }
            for (unsigned t = 0; t < VS_TRACKS; ++t) {
                struct vs_voice *v = &voice[t];
                if (v->ratchet_left > 0 && --v->ratchet_count <= 0) {
                    if (v->teeth && !coef[t].teeth) v->ratchet_left = 0;   /* TEETH went away: a new pattern, or the knob */
                    else {
                        if (!v->teeth) next_coef = v->vc;       /* rolls keep the step's locks; TEETH outlasts them */
                        voice_trigger(t, (unsigned)v->ratchet_vel, 0, (unsigned)v->note);
                        --v->ratchet_left; v->ratchet_count = v->ratchet_every;
                    }
                }
                if (t == 0 || v->amp || v->nz_env || v->click || v->ring) voice_run(t, 1, blast);
            }
        }

        if (link_on && (link_wait -= (int32_t)len) <= 0 && (link_n < 12u || !running)) link_clock();
        if (shat_on) shat_run(len);
        fx_run(out + 2 * n, len, blast);
        seam_run(out + 2 * n, len);
        n += len;
    }
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        int32_t a = act_peak[t] >> 22;                      /* Q30 -> 0..256 */
        activity[t] = (uint8_t)(a > 255 ? 255 : a);
    }
    link_block();
    int32_t pv = peak_hold >> 16;
    peak_view = (uint8_t)(pv > 255 ? 255 : pv);
}

/* ------------------------------------------------------------------ */
/* Text                                                                */
/* ------------------------------------------------------------------ */
/* The display curves: round(base * 2^(oct * v / 127)), oct in 1/4096 octaves
 * (PDEC 1-512 ms, DECAY 2-4096 ms, CHRATE 0.05-4.85 Hz). Linear between the
 * semitones of semi_q15: within a millisecond of the exact curve. */
VS_CTRL static int disp_exp(int v, int base, int oct)
{
    int e = v * oct / 127, n = (e & 4095) * 12, i = n >> 12;
    int lo = semi_q15[i], hi = i < 11 ? semi_q15[i + 1] : 65536;
    return ((base << (e >> 12)) * (lo + ((hi - lo) * (n & 4095) >> 12)) + (1 << 14)) >> 15;
}
#define disp_pdec_ms(v) disp_exp(v, 1, 9 * 4096)
#define disp_decay_ms(v) disp_exp(v, 2, 11 * 4096)
#define disp_chrate_c(v) disp_exp(v, 5, 27033)

VS_CTRL static void put_int(char *o, int v)
{
    char tmp[8]; int n = 0, neg = v < 0; unsigned u = (unsigned)(neg ? -v : v);
    do { tmp[n++] = (char)('0' + u % 10); u /= 10; } while (u && n < 6);
    int k = 0; if (neg) o[k++] = '-';
    while (n) o[k++] = tmp[--n];
    o[k] = 0;
}
VS_CTRL static void put_str(char *o, const char *s) { int i = 0; while (s[i] && i < 7) { o[i] = s[i]; ++i; } o[i] = 0; }
VS_CTRL static void put_suffix(char *o, int v, const char *suf)
{
    put_int(o, v); int i = 0; while (o[i]) ++i;
    for (int k = 0; suf[k] && i < 7; ++k) o[i++] = suf[k];
    o[i] = 0;
}
VS_CTRL static void put_ms(char *o, int ms)
{
    if (ms < 1000) { put_suffix(o, ms, "MS"); return; }
    int ds = (ms + 50) / 100;
    put_int(o, ds / 10); int i = 0; while (o[i]) ++i;
    o[i++] = '.'; o[i++] = (char)('0' + ds % 10); o[i++] = 'S'; o[i] = 0;
}

VS_CTRL const char *vs_param_name(unsigned p) { return p < VS_NPARAM ? param_names[p] : ""; }
VS_CTRL const char *vs_mparam_name(unsigned p) { return p < VS_NMPARAM_ALL ? mparam_names[p] : ""; }
/* Struck metal: its first three pages are its own, the rest are the drums' */
VS_CTRL const char *vs_sound_page(unsigned t, unsigned page)
{
    static const char *const metal_pages[3] = { "METAL", "SHELL", "HAMMER" };
    return VS_IS_METAL(t) && page < 3 ? metal_pages[page] : 0;
}
VS_CTRL const char *vs_param_label(unsigned t, unsigned p)
{
    static const char *const metal_names[12] = {
        "TUNE", "RING", "BEND", "B.DEC", "SHAPE", "SPREAD", "DAMP", "RES", "H.PITCH", "HAMMER", "H.DEC", "STRIKE" };
    if (t == 0 && st.param[0][VS_DUCK]) {                /* KICK in its lane */
        if (p == VS_SUB) return "BOOM";
        if (p == VS_CHO) return "RUMBLE";
        if (p == VS_PAN) return "LOW";
    }
    return VS_IS_METAL(t) && p < 12 ? metal_names[p] : vs_param_name(p);
}
/* A save from before the two synths (BASS and 2OSC) became struck metal:
 * those tracks keep their steps, TUNE, sends, LEVEL and PAN and take the
 * shipped kit's metal; their locks and LFOs meant synth settings and go.
 * In every pattern's sound (v13), or in the one sound before, which every
 * pattern then gets. */
VS_CTRL void vs_state_migrate(struct vs_state *s, unsigned version)
{
    for (unsigned q = 0; q <= VS_PATTERNS; ++q) {       /* the last one: the sound in use */
        uint8_t (*param)[VS_NPARAM] = q < VS_PATTERNS ? s->kit[q].param : s->param;
        uint8_t (*lfo)[2][4] = q < VS_PATTERNS ? s->kit[q].lfo : s->lfo;
        for (unsigned t = 0; t < VS_TRACKS; ++t) {
            static const uint8_t off[2][4] = { { 0, 3, 64, 0 }, { 0, 3, 64, 0 } };
            if (VS_IS_METAL(t))
                for (unsigned p = VS_DECAY; p < VS_NPARAM; ++p)
                    if ((p < VS_CHO || p > VS_DUCK) && p != VS_LEVEL && p != VS_PAN) param[t][p] = default_kit[t][p];
            if (VS_IS_METAL(t) || version < 11u) copy(lfo[t], off, sizeof off);   /* before v11: no LFOs */
        }
        for (unsigned i = 0; q < VS_PATTERNS && i < VS_LOCKS; ++i)
            if (VS_IS_METAL(s->lock[q][i].track)) s->lock[q][i].step = 0xff;
    }
    if (version < 13u) kit_all(s);
    shat_defaults(s);
}
VS_CTRL const char *vs_track_name(unsigned t) { return t < VS_TRACKS ? track_names[t] : ""; }

VS_CTRL void vs_param_format(unsigned t, unsigned p, char out[8]) { vs_value_format(t, p, st.param[t][p], out); }

VS_CTRL void vs_value_format(unsigned t, unsigned p, int v, char out[8])
{
    if (v < 0) v = 0;
    if (v > 127) v = 127;
    if (VS_IS_METAL(t) && p == VS_HOLD) { put_str(out, metal_text[(v * VS_NMETAL) >> 7]); return; }
    switch (p) {
    case VS_TUNE: vs_note_name(t, 0, out); break;
    case VS_PDEC: put_ms(out, disp_pdec_ms(v)); break;
    case VS_HOLD: if (!v) put_str(out, "OFF"); else put_ms(out, 5 + v * v * 2000 / 16129); break;
    case VS_FMDEC: case VS_NZDEC: case VS_DECAY: put_ms(out, disp_decay_ms(v)); break;
    case VS_RATIO: put_str(out, ratio_text[v >> 3]); break;
    case VS_DTYPE: put_str(out, dist_text[(v * VS_NDIST) >> 7]); break;
    case VS_NZTYPE: put_str(out, t == VS_TEETH_T && v == VS_TEETH ? "TEETH" : noise_text[(v * VS_NNOISE) >> 7]); break;
    case VS_BIAS: if (v == 64) put_str(out, "0"); else put_int(out, v - 64); break;
    case VS_BITS: if (!v) put_str(out, "OFF"); else put_suffix(out, 16 - (v * 14 + 63) / 127, " BIT"); break;
    case VS_RATE: if (!v) put_str(out, "OFF"); else { out[0] = '/'; put_int(out + 1, 1 + v * v * 31 / 16129); } break;
    case VS_MIX: put_suffix(out, (v * 100 + 63) / 127, "%"); break;
    case VS_GATE: if (!v) put_str(out, "OFF"); else put_ms(out, 10 + v * v * 600 / 16129); break;
    case VS_NZTONE: if (v < 64) put_suffix(out, 64 - v, " DK"); else put_suffix(out, v - 63, " BR"); break;
    case VS_PAN:
        if (t == 0 && st.param[0][VS_DUCK]) put_int(out, v);
        else if (v == 64) put_str(out, "C");
        else if (v < 64) put_suffix(out, 64 - v, "L"); else put_suffix(out, v - 64, "R");
        break;
    case VS_CHOKE: { int g = (v * 4) >> 7; if (!g) put_str(out, "NONE"); else { out[0] = 'G'; out[1] = (char)('0' + g); out[2] = 0; } break; }
    case VS_PAMT: { int c = (v * 60 + 63) / 127; put_int(out, c / 10); int i = 0; while (out[i]) ++i;
                    out[i++] = '.'; out[i++] = (char)('0' + c % 10); out[i++] = 'O'; out[i++] = 'C'; out[i] = 0; break; }
    default: put_int(out, v); break;
    }
}

VS_CTRL void vs_mparam_format(unsigned p, char out[8])
{
    int v = vs_mparam_get(p);
    switch (p) {
    case VS_M_SHSIZE: { static const char *const sz[4] = { "FALL", "1/16", "1/32", "1/64" }; put_str(out, sz[v >> 5]); break; }
    case VS_M_DLTIME: put_str(out, div_text[(v * 12) >> 7]); break;
    case VS_M_DTYPE: put_str(out, dist_text[(v * VS_NDIST) >> 7]); break;
    case VS_M_BIAS: if (v == 64) put_str(out, "0"); else put_int(out, v - 64); break;
    case VS_M_BITS: if (!v) put_str(out, "OFF"); else put_suffix(out, 16 - (v * 14 + 63) / 127, " BIT"); break;
    case VS_M_MIX: put_suffix(out, (v * 100 + 63) / 127, "%"); break;
    case VS_M_TEMPO: put_int(out, v); break;
    case VS_M_SWING: put_suffix(out, 50 + (v * 2475 + 6350) / 12700, "%"); break;
    case VS_M_RVGATE: if (!v) put_str(out, "OFF"); else put_ms(out, 20 + v * 400 / 127); break;
    case VS_M_CHRATE: { int c = disp_chrate_c(v);
                        put_int(out, c / 100); int i = 0; while (out[i]) ++i; out[i++] = '.';
                        out[i++] = (char)('0' + (c / 10) % 10); out[i++] = (char)('0' + c % 10); out[i] = 0; break; }
    default: put_int(out, v); break;
    }
}

/* ------------------------------------------------------------------ */
/* Persistence helpers                                                 */
/* ------------------------------------------------------------------ */
VS_CTRL uint32_t vs_crc32(const void *data, size_t bytes)
{
    const uint8_t *p = (const uint8_t *)data; uint32_t c = 0xffffffffu;
    while (bytes--) {
        c ^= *p++;
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}

/* a sound: its settings and effects, and its LFOs */
VS_CTRL static int kit_valid(const uint8_t *p, const uint8_t *l)
{
    for (unsigned i = 0; i < offsetof(struct vs_kit, lfo); ++i) if (p[i] > 127) return 0;
    for (unsigned i = 0; i < VS_TRACKS * 2u; ++i, l += 4)
        if (l[0] > VS_NPARAM || l[1] >= VS_LFO_RATES || l[2] > 127 || l[3] >= VS_LFO_SHAPES) return 0;
    return 1;
}
VS_CTRL int vs_state_valid(const struct vs_state *s)
{
    if (!kit_valid((const uint8_t *)s, s->lfo[0][0])) return 0;
    for (unsigned q = 0; q < VS_PATTERNS; ++q) if (!kit_valid((const uint8_t *)&s->kit[q], s->kit[q].lfo[0][0]) || ((s->shatter[q][0] | s->shatter[q][1] | s->shatter[q][2] | s->shatter[q][3]) & 128)) return 0;
    for (unsigned p = VS_NFX; p < VS_NMPARAM; ++p) {
        if (p == VS_M_TEMPO) { if (s->mparam[p] < 40 || s->mparam[p] > 250) return 0; }
        else if (s->mparam[p] > 127) return 0;
    }
    if (s->current >= VS_PATTERNS) return 0;
    if (s->slot >= VS_SLOTS && s->slot != 0xff) return 0;
    for (unsigned t = 0; t < VS_TRACKS; ++t) if (s->bass[t] > 127) return 0;
    if (s->song_len > VS_SONG_LEN || s->song_on > 1 || s->song_stop > 1) return 0;
    for (unsigned i = 0; i < s->song_len; ++i)
        if (s->song[i].pattern >= VS_PATTERNS || !s->song[i].bars || s->song[i].bars > 64) return 0;
    for (unsigned q = 0; q < VS_PATTERNS; ++q)
        for (unsigned i = 0; i < VS_LOCKS; ++i) {
            const struct vs_lock *l = &s->lock[q][i];
            if (l->step != 0xff && (l->step >= VS_MAX_STEPS || l->track >= VS_TRACKS ||
                                    l->param >= VS_NPARAM || l->value > 127)) return 0;
        }
    for (unsigned i = 0; i < VS_NAME_LEN; ++i)
        if (s->name[i] < 0x20 || s->name[i] > 0x5f) return 0;
    for (unsigned i = 0; i < VS_PATTERNS; ++i)
        for (unsigned t = 0; t < VS_TRACKS; ++t)
            if (s->pattern[i].length[t] < 1 || s->pattern[i].length[t] > VS_MAX_STEPS) return 0;
    return 1;
}
