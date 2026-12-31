/* Host test: KICK's lane. DUCK up: the kick is louder than the mix's ceiling
 * lets it be otherwise, the rest dips under it, RUMBLE fills the gap after it
 * and dies away to nothing. */
#include <stdio.h>
#include <stdlib.h>
#include "../engine/vs_engine.h"
static int32_t b[256];
static int32_t loudest(int from_ms, int to_ms)      /* of one stretch, after a fresh start of the clock */
{
    int32_t pk = 0;
    for (int i = 0; i < to_ms * 441 / 1280; ++i) {
        vs_render(b, 128);
        if (i >= from_ms * 441 / 1280) for (int k = 0; k < 256; ++k) if (abs(b[k]) > pk) pk = abs(b[k]);
    }
    return pk;
}
static int32_t hit(int duck, int rumble, int from_ms, int to_ms)
{
    vs_engine_load_stock(0); vs_engine_apply_all();
    vs_param_set(0, VS_DUCK, duck); vs_param_set(0, VS_CHO, rumble);
    vs_trigger(0, 127);
    int32_t r = loudest(from_ms, to_ms);
    vs_transport(0); loudest(0, 300);
    return r;
}
/* how loud the kick's lows are: a slow average of 200 ms after a hit, folded in half by RECT unless they are kept clean */
static int32_t lows(int low)
{
    vs_engine_load_stock(0); vs_engine_apply_all();
    vs_param_set(0, VS_CHO, 0); vs_param_set(0, VS_SUB, 0); vs_param_set(0, VS_CLICK, 0); vs_param_set(0, VS_NOISE, 0);
    vs_param_set(0, VS_DTYPE, 70); vs_param_set(0, VS_SHAPE, 127); vs_param_set(0, VS_PAN, low);
    vs_trigger(0, 127);
    int32_t pk = 0; int64_t lp = 0;
    for (int i = 0; i < 70; ++i) {
        vs_render(b, 128);
        for (int k = 0; k < 256; k += 2) { lp += (b[k] - lp) / 128; if (i > 14 && llabs(lp) > pk) pk = (int32_t)llabs(lp); }
    }
    vs_transport(0); loudest(0, 300);
    return pk;
}
int main(void)
{
    vs_engine_init();
    int32_t in_mix = hit(0, 0, 0, 200), in_lane = hit(80, 0, 0, 200);
    if (in_lane < in_mix + in_mix / 5) { printf("FAIL: the lane gives the kick no more room (%d, %d)\n", in_mix, in_lane); return 1; }
    int32_t none = lows(0), kept = lows(64), more = lows(110);
    if (kept < 3 * none || more <= kept) { printf("FAIL: LOW under the dirt (%d, %d, %d)\n", none, kept, more); return 1; }
    int32_t dry = hit(80, 0, 400, 500), wet = hit(80, 127, 400, 500);
    if (wet < 1000000 || dry > wet / 8) { printf("FAIL: RUMBLE after the kick (%d, %d)\n", dry, wet); return 1; }
    vs_engine_load_stock(0); vs_param_set(0, VS_CHO, 127); vs_engine_apply_all();
    vs_trigger(0, 127); loudest(0, 5000);
    if (loudest(0, 500)) { printf("FAIL: RUMBLE never ends\n"); return 1; }
    printf("kick lane: %.2f in the mix, %.2f in its lane, rumble %.2f\n", in_mix / 8388608.0, in_lane / 8388608.0, wet / 8388608.0);
    return 0;
}
