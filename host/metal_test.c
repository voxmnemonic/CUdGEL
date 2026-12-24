/* Host test: PIPE and SLAB (struck metal) ring in tune, for as long as RING
 * says, die to silence and never run away; SHATTER catches a hit, repeats
 * and breaks it, and lets go at once; POSSESSED crawls. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../engine/vs_engine.h"

static float rec[VS_SR * 12];
static double take(unsigned ms)               /* render ms into rec; the loudest sample */
{
    int32_t buf[256]; double pk = 0; unsigned n = 0;
    while (n < ms * 441u / 10u && n + 128 <= sizeof rec / sizeof rec[0]) {
        vs_locks_prepare();
        vs_render(buf, 128);
        for (int i = 0; i < 128; ++i) { double x = buf[2 * i] / 16777216.0; rec[n++] = (float)x; if (fabs(x) > pk) pk = fabs(x); }
    }
    return pk;
}
static void fail(const char *m, double a, double b) { printf("FAIL metal: %s (%g, %g)\n", m, a, b); exit(1); }
static double tone(double hz, unsigned at, unsigned n)   /* level of one frequency in rec */
{
    double a = 0, b = 0;
    for (unsigned i = 0; i < n; ++i) {
        double w = 0.5 - 0.5 * cos(2 * M_PI * i / n), p = 2 * M_PI * hz * i / VS_SR;
        a += w * rec[at + i] * cos(p); b += w * rec[at + i] * sin(p);
    }
    return sqrt(a * a + b * b) / n;
}
static double pitch(double want)              /* the strongest frequency within a semitone and a half, in cents off */
{
    double best = 0, at = 0;
    for (double c = -150; c <= 150; c += 2) { double l = tone(want * pow(2, c / 1200), 4410, 22050); if (l > best) best = l, at = c; }
    return at;
}
static void dry(void)                         /* stopped and silent, the shipped kit with no sends */
{
    int32_t buf[256];
    vs_perf(0); vs_shatter(0); vs_transport(0); vs_render(buf, 128); vs_transport(0); vs_render(buf, 128);
    vs_engine_init();
    for (unsigned t = 0; t < VS_TRACKS; ++t) for (unsigned p = VS_CHO; p <= VS_DUCK; ++p) vs_param_set(t, p, 0);
    vs_mparam_set(VS_M_DRIVE, 0);
}
static double rms(unsigned at, unsigned n) { double s = 0; for (unsigned i = 0; i < n; ++i) s += rec[at + i] * rec[at + i]; return sqrt(s / n); }

int main(void)
{
    const unsigned P = VS_METAL_T, S = VS_METAL2_T;
    dry();
    /* in tune, damped or not, over the range, on step notes too */
    vs_param_set(P, VS_DRIVE, 0); vs_param_set(P, VS_SUB, 0); vs_param_set(P, VS_VARY, 0); vs_param_set(P, VS_DECAY, 110); vs_param_set(P, VS_HOLD, 39);
    double worst = 0;
    static const uint8_t tunes[4] = { 24, 36, 54, 80 }, damps[3] = { 0, 60, 127 };
    vs_key_step(1); while (vs_key_step(0) != 12) vs_key_step(1);         /* no key: each track's own TUNE */
    for (int i = 0; i < 4; ++i) for (int d = 0; d < 3; ++d) {
        vs_param_set(P, VS_TUNE, tunes[i]); vs_param_set(P, VS_SNAP, damps[d]);
        take(100); vs_trigger(P, 110); take(700);
        double hz = 20.6017 * pow(2, ((tunes[i] * 84 + 63) / 127) / 12.0), c = pitch(hz);
        if (fabs(c) > fabs(worst)) worst = c;
        if (fabs(c) > 25) fail("out of tune", hz, c);
        vs_transport(0); take(200); vs_transport(0); take(10);
    }
    /* RING: longer is longer, and it always ends in digital silence */
    vs_param_set(P, VS_TUNE, 36); vs_param_set(P, VS_SNAP, 20);
    double len[2];
    for (int i = 0; i < 2; ++i) {
        vs_param_set(P, VS_DECAY, i ? 100 : 50); vs_trigger(P, 110); take(12000 - 20);
        double p0 = rms(441, 2205); unsigned n = 2205; while (n < VS_SR * 11 && rms(n, 1024) > p0 * 0.03) n += 1024;
        len[i] = n * 1000.0 / VS_SR;
        if (take(500) != 0) fail("still sounding after 12 s", i, 0);
    }
    if (len[1] < len[0] * 3) fail("RING does not set the length", len[0], len[1]);
    /* the worst anyone can set: every shape, endless ring, all noise, struck on every step for 8 s */
    double loud = 0;
    for (int shape = 0; shape < 5; ++shape) {
        dry();
        for (unsigned k = 0; k < 2; ++k) {
            unsigned t = k ? S : P;
            vs_param_set(t, VS_HOLD, 13 + 26 * shape); vs_param_set(t, VS_DECAY, 127); vs_param_set(t, VS_SNAP, 0); vs_param_set(t, VS_NOISE, 127);
            vs_param_set(t, VS_NZDEC, 127); vs_param_set(t, VS_INDEX, 127); vs_param_set(t, VS_FMDEC, 127); vs_param_set(t, VS_CLICK, 127);
            vs_param_set(t, VS_PAMT, 127); vs_param_set(t, VS_SUB, 127); vs_param_set(t, VS_TUNE, k ? 127 : 0); vs_param_set(t, VS_LEVEL, 127);
            for (int i = 0; i < 16; ++i) vs_state()->pattern[0].steps[t][i] = VS_STEP_ON | (uint8_t)(i << 4);
        }
        vs_transport(1); double a = take(8000); if (a > loud) loud = a;
        if (a > 1.0 || a < 0.05) fail("runs away, or chokes", shape, a);
        vs_transport(0); take(400); if (take(200) != 0) fail("STOP leaves it ringing", shape, 0);
    }
    /* GATE is a hand on the metal */
    dry(); vs_param_set(P, VS_DECAY, 120); vs_param_set(P, VS_GATE, 60); vs_trigger(P, 110); take(1000);
    double ga = rms(1000, 3000), gb = rms(30000, 3000); if (gb > ga * 0.02) fail("GATE does not damp it", ga, gb);

    /* a locked hit keeps its sound while other tracks' locks come and go (they once shared its buffer) */
    float *solo = malloc(sizeof(float) * VS_SR);
    for (int pass = 0; pass < 2; ++pass) {
        dry(); struct vs_state *z = vs_state();
        for (unsigned t = 0; t < VS_TRACKS; ++t) { vs_lock_clear(0, 0xff, t); for (int i = 0; i < 64; ++i) z->pattern[0].steps[t][i] = 0; z->pattern[0].length[t] = 16; }
        z->pattern[0].steps[P][0] = VS_STEP_ON; vs_lock_set(0, 0, P, VS_DECAY, 118); vs_lock_set(0, 0, P, VS_HOLD, 91);
        for (unsigned i = 1; pass && i < 9; ++i) { z->pattern[0].steps[3][i] = VS_STEP_ON; vs_lock_set(0, i, 3, VS_DECAY, 30); vs_param_set(3, VS_LEVEL, 0); }
        vs_transport(1); take(1000);
        for (unsigned i = 0; i < 44000; ++i) { if (!pass) solo[i] = rec[i]; else if (fabs(solo[i] - rec[i]) > 0.001) fail("another track's lock changed a ringing hit", i, 0); }
    }
    free(solo);
    /* SHATTER, stopped: holding a silent snare strikes it, then it repeats; let go, it ends */
    dry(); vs_mparam_set(VS_M_SHSIZE, 48); vs_mparam_set(VS_M_SHCRUSH, 0); vs_mparam_set(VS_M_SHDROP, 0); vs_mparam_set(VS_M_SHFADE, 0);
    vs_mparam_set(VS_M_TEMPO, 120); take(100);
    vs_shatter(1u << 1); double s1 = take(2000);
    unsigned st = VS_SR * 60 / 120 / 4;
    double r1 = rms(st * 1, st), r2 = rms(st * 9, st), dif = 0, lev = 0;
    for (unsigned i = 200; i < st - 200; ++i) { double d = rec[st * 4 + i] - rec[st * 8 + i]; dif += d * d; lev += rec[st * 4 + i] * rec[st * 4 + i]; }
    if (s1 < 0.05 || r2 < r1 * 0.9 || r1 < 0.01) fail("SHATTER does not repeat", r1, r2);
    if (dif > lev * 0.01) fail("SHATTER's repeats drift", dif, lev);
    vs_shatter(0); take(50); take(500); if (rms(4000, 8000) > 0.0005) fail("SHATTER does not let go", rms(4000, 8000), 0);
    /* FALL: the pieces get shorter; a slow tempo's step does not fit the buffer and still repeats */
    vs_mparam_set(VS_M_SHSIZE, 0); vs_mparam_set(VS_M_TEMPO, 40); vs_shatter(1u << 1); take(6000);
    if (rms(VS_SR * 5, VS_SR) < 0.005) fail("SHATTER at 40 BPM", rms(VS_SR * 5, VS_SR), 0);
    vs_shatter(0); take(300);
    /* playing: the other tracks and the pattern go on under it; after, it is where it would have been */
    dry(); vs_transport(1); take(1000); vs_shatter(1u << 0 | 1u << S); double pl = take(3000); vs_shatter(0); take(3);
    unsigned pos = vs_track_position(0); take(3000);
    if (pl > 1.0 || !vs_running()) fail("SHATTER while playing", pl, pos);
    vs_shatter(1u << P); take(500); vs_transport(0); take(300);
    if (take(300) != 0) fail("STOP while SHATTER is held", 0, 0);
    vs_shatter(0); vs_transport(1);

    /* POSSESSED: the loop crawls on through the pattern instead of sticking on one step */
    take(200);
    vs_perf(VS_PERF_POSSESS | VS_PERF_GLITCH);
    unsigned seen = 0, last = 99, backs = 0;
    for (int i = 0; i < 400; ++i) {           /* about 8 s, a step is ~120 ms */
        take(20);
        unsigned q = vs_track_position(0);
        if (q != last) { if (last != 99 && ((q + 16 - last) & 15) > 8) ++backs; seen |= 1u << (q & 15); last = q; }
    }
    int npos = 0; for (int k = 0; k < 16; ++k) npos += seen >> k & 1;
    if (npos < 12 || backs < 4) fail("POSSESSED does not crawl through the pattern", npos, backs);
    printf("metal: at worst %.0f cents off, RING 50/100 rings %.0f/%.0f ms, loudest %.2f; SHATTER repeats at %.3f/%.3f; possessed %d steps\n",
           worst, len[0], len[1], loud, r1, r2, npos);
    return 0;
}
