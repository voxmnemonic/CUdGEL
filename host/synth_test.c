/* Host test (clean build): the BASS synth holds a note for LENGTH at its
 * SUSTAIN, then RELEASE takes it to silence; a filter envelope moves the
 * brightness. Build with -DVS_UI_CLEAN=1. */
#include <stdio.h>
#include <stdlib.h>
#include "../engine/vs_engine.h"

static double peak_ms(unsigned ms)        /* the loudest sample over the next ms */
{
    int32_t buf[256]; double pk = 0;
    for (unsigned n = 0; n < ms * 441u / 10u; n += 128) {
        vs_render(buf, 128);
        for (int i = 0; i < 128; ++i) { double x = buf[2 * i] / 16777216.0; if (x < 0) x = -x; if (x > pk) pk = x; }
    }
    return pk;
}
static double bright_ms(unsigned ms)      /* slope power against power: more highs, higher */
{
    int32_t buf[256]; double dif = 0, lev = 0, last = 0;
    for (unsigned n = 0; n < ms * 441u / 10u; n += 128) {
        vs_render(buf, 128);
        for (int i = 0; i < 128; ++i) {
            double x = buf[2 * i] / 16777216.0;
            dif += (x - last) * (x - last); lev += x * x; last = x;
        }
    }
    return lev > 0 ? dif / lev : 0;
}
static void fail(const char *m, double a, double b) { printf("synth: %s (%g, %g)\n", m, a, b); exit(1); }

int main(void)
{
    vs_engine_init();
    for (unsigned t = 0; t < VS_TRACKS; ++t) { vs_param_set(t, VS_CHO, 0); vs_param_set(t, VS_DLY, 0); vs_param_set(t, VS_VRB, 0); }
    const unsigned B = 2;
    vs_param_set(B, VS_GATE, 100);            /* LENGTH: 382 ms */
    vs_param_set(B, VS_CLICK, 100);           /* SUSTAIN 79% */
    vs_param_set(B, VS_NZTONE, 70);           /* RELEASE 134 ms */
    vs_param_set(B, VS_PAMT, 64);             /* no filter envelope yet */
    vs_trigger(B, 127);
    peak_ms(60);
    double a = peak_ms(100), b = peak_ms(100);
    if (a < 0.02 || b < 0.8 * a) fail("SUSTAIN does not hold", a, b);
    peak_ms(200);                             /* past LENGTH */
    double c = peak_ms(800), d = peak_ms(200);
    if (d > 0.0005) fail("RELEASE does not end in silence", c, d);
    /* ATTACK: slow, so the first 20 ms are quiet next to the held level */
    vs_param_set(B, VS_HOLD, 80);
    vs_trigger(B, 127);
    double e = peak_ms(20); peak_ms(400);
    double f = peak_ms(100);
    if (e > 0.5 * f) fail("ATTACK is not slow", e, f);
    vs_param_set(B, VS_HOLD, 0);
    peak_ms(1000);
    /* ENV AMT: a filter envelope opens the low-pass, then it closes */
    vs_param_set(B, VS_PAMT, 127); vs_param_set(B, VS_TONE, 10); vs_param_set(B, VS_PDEC, 90); vs_param_set(B, VS_NOISE, 0);
    vs_param_set(B, VS_RES, 0); vs_param_set(B, VS_SUB, 0); vs_param_set(B, VS_DRIVE, 0);
    vs_param_set(B, VS_TUNE, 60);
    vs_trigger(B, 127);
    double open = bright_ms(30); peak_ms(150);
    double shut = bright_ms(30);
    if (open <= shut * 2) fail("the filter envelope does not sweep", open, shut);
    /* a held key: the note sustains past LENGTH until it lets go, then releases */
    vs_param_set(B, VS_PAMT, 64); vs_param_set(B, VS_TONE, 100);
    peak_ms(1500);
    vs_hold(1u << B); vs_trigger_note(B, 100, 0);
    peak_ms(1000);                            /* well past LENGTH's 382 ms */
    double h = peak_ms(100);
    vs_hold(0);
    peak_ms(800);
    double r = peak_ms(100);
    if (h < 0.02 || r > 0.0005) fail("a held key does not sustain, then release", h, r);
    /* OSC 2: a fifth up, mixed in, brightens the open note; MIX 0 leaves it as it was */
    vs_param_set(B, VS_TONE, 127); vs_param_set(B, VS_NZTYPE, 0); vs_param_set(B, VS_GATE, 127);
    peak_ms(1000);
    vs_trigger(B, 127); peak_ms(50); double o1 = bright_ms(50); peak_ms(1500);
    vs_param_set(B, VS_RATIO, 0); vs_param_set(B, VS_INDEX, 85); vs_param_set(B, VS_FDBK, 127);
    vs_trigger(B, 127); peak_ms(50); double o2 = bright_ms(50); peak_ms(1500);
    if (o2 < o1 * 1.5) fail("OSC 2 does not add its fifth", o1, o2);
    printf("synth: sustain %.3f/%.3f, release to %.5f, attack %.3f of %.3f, brightness %.3f -> %.3f, held %.3f then %.5f, osc 2 %.4f -> %.4f\n",
           a, b, d, e, f, open, shut, h, r, o1, o2);
    return 0;
}
