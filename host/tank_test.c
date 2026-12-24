/* Host test: the TANK. REGEN sets how long it rings, past 100% it swells but
 * stays bounded in every NODE, ENTOMB holds, DESCENT falls, STOP lets it ring
 * out, a second STOP empties it, and an idle machine is silent. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../engine/vs_engine.h"
#define B 64
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); ++fails; } } while (0)
static int32_t b[2 * B];
static double run(double s)                         /* rms over the last quarter */
{
    long n = (long)(s * VS_SR / B), k = 0; double e = 0;
    for (long i = 0; i < n; ++i) { vs_render(b, B); if (i >= n * 3 / 4) for (int j = 0; j < 2 * B; ++j) { e += (double)b[j] * b[j]; ++k; } }
    return sqrt(e / (double)(k ? k : 1)) / 8388608.0;
}
static double peak(double s)
{
    double p = 0; for (long i = 0; i < (long)(s * VS_SR / B); ++i) { vs_render(b, B); for (int j = 0; j < 2 * B; ++j) { double a = fabs((double)b[j]) / 8388608.0; if (a > p) p = a; } }
    return p;
}
static void fresh(void)
{
    vs_engine_new_project(); vs_mparam_set(VS_M_WANDER, 20); vs_mparam_set(VS_M_SINK, 64); vs_mparam_set(VS_M_CHRET, 0);
    vs_mparam_set(VS_M_DRIVE, 0); vs_mparam_set(VS_M_DKDEPTH, 0);
    for (int t = 0; t < 3; ++t) { vs_param_set((unsigned)t, VS_VRB, 127); vs_param_set((unsigned)t, VS_CHO, 0); }
    vs_perf(0); vs_transport(0); run(0.01); vs_transport(0); run(0.01); vs_transport(1); run(0.05);
}
static void hit(void) { vs_trigger_note(VS_LEAD_T, 110, 4); }
int main(void)
{
    vs_engine_init();
    static const int rg[4] = { 40, 70, 92, 104 }; double last = 0;
    for (int i = 0; i < 4; ++i) {                    /* time to fall 30 dB after the note */
        fresh(); vs_mparam_set(VS_M_REGEN, rg[i]); vs_mparam_set(VS_M_NODE, 0); hit(); run(0.5);
        double a = run(0.1), t = 0.1; while (t < 30 && run(0.1) > a * 0.0316) t += 0.1;
        printf("REGEN %d: -30 dB in %.1f s\n", rg[i], t);
        CHECK(t > last, "REGEN %d should ring longer", rg[i]); last = t;
    }
    for (int nd = 0; nd < 4; ++nd) for (int dn = 0; dn <= 127; dn += 127) for (int dr = 0; dr <= 127; dr += 127) {
        fresh(); vs_mparam_set(VS_M_REGEN, 127); vs_mparam_set(VS_M_NODE, nd * 32 + 16); vs_mparam_set(VS_M_DENSE, dn); vs_mparam_set(VS_M_TDRIVE, dr);
        hit(); run(1); double a = run(1), z = run(25), p = peak(1);
        printf("node %d dense %3d drive %3d: %.4f after 2 s, %.4f after 27 s, peak %.3f\n", nd, dn, dr, a, z, p);
        CHECK(z > 0.003 && p < 0.99, "past 100%% it holds and stays bounded");
    }
    fresh(); vs_mparam_set(VS_M_REGEN, 60); hit(); run(0.6); vs_perf(VS_PERF_ENTOMB);
    double f0 = run(1), f1 = run(20); vs_perf(0); double f2 = run(6);
    printf("ENTOMB: %.4f, 20 s on %.4f, let go %.5f\n", f0, f1, f2);
    CHECK(f1 > f0 * 0.6 && f1 < f0 * 1.6, "ENTOMB holds the tail"); CHECK(f2 < f1 * 0.1, "and lets it go");
    fresh(); vs_mparam_set(VS_M_REGEN, 127); hit(); run(3); vs_transport(0); double s0 = run(0.4), s1 = run(20);
    printf("STOP at REGEN 127: %.4f, 20 s on %.6f\n", s0, s1);
    CHECK(s0 > 0.002, "STOP lets the tail ring"); CHECK(s1 < s0 * 0.05, "STOP: it dies even past 100%%");
    vs_transport(0); run(0.05); double z = peak(1); CHECK(z == 0, "a second STOP is silence (%.7f)", z);
    fresh(); vs_mparam_set(VS_M_REGEN, 80); hit(); run(30); z = peak(1); printf("left alone: %.7f\n", z); CHECK(z == 0, "a tail ends in true silence");
    for (int m = 1; m < 16; ++m) { fresh(); vs_perf((unsigned)m); hit(); run(0.3); vs_trigger_note(VS_DRONE_T, 120, 2); double p = peak(3); CHECK(p < 0.995, "moves %d bounded (%.3f)", m, p); }
    if (fails) return 1;
    puts("tank: all checks passed"); return 0;
}
