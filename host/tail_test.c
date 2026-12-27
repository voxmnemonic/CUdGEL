/* Host test: one hit into the FX must die away to digital silence. A shift
 * that rounds toward minus infinity in the reverb's loops once kept a
 * -44 dB hiss going forever after the first snare. */
#include <stdio.h>
#include "../engine/vs_engine.h"

static double silent_after(int size, int damp)
{
    vs_engine_init(); vs_engine_load_stock(VS_IRON); vs_engine_apply_all();
    if (size >= 0) vs_mparam_set(VS_M_RVSIZE, (unsigned)size);
    if (damp >= 0) vs_mparam_set(VS_M_RVDAMP, (unsigned)damp);
    int32_t b[256];
    for (int i = 0; i < 100; ++i) vs_render(b, 128);
    vs_trigger(1, 127);                         /* SNAR: routed to chorus, delay and reverb */
    int last = -1;
    for (int i = 0; i < 344 * 20; ++i) {
        vs_render(b, 128);
        for (int k = 0; k < 256; ++k) if (b[k]) { last = i; break; }
    }
    return (last + 1) * 128.0 / VS_SR;
}

int main(void)
{
    double a = silent_after(-1, -1), b = silent_after(127, 0);
    printf("snare tail: silent after %.1f s (default FX), %.1f s (largest, brightest reverb)\n", a, b);
    if (a > 8.0 || b > 15.0) { printf("FAIL: the FX tail never dies away\n"); return 1; }
    return 0;
}
