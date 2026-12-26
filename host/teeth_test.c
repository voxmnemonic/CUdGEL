/* Host test: TEETH, STMP's self-playing noise type. One hit runs its whole
 * phrase and ends in silence; turning in and out of it swaps the sound; a
 * save from before it (NZ.TYPE at 127) still plays RING. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../engine/vs_engine.h"

#define T VS_TEETH_T
static int fails;
#define CHECK(c, what) do { if (!(c)) { printf("FAIL: %s\n", what); ++fails; } } while (0)

static int32_t run_ms(unsigned ms)              /* the peak of the last block */
{
    int32_t b[256], pk = 0;
    for (unsigned n = 0; n < ms * 44100u / 128000u + 1u; ++n) {
        vs_render(b, 128); pk = 0;
        for (int i = 0; i < 256; ++i) if (abs(b[i]) > pk) pk = abs(b[i]);
    }
    return pk;
}
static unsigned hits_of(unsigned ms)
{
    unsigned h = vs_track_hits(T);
    run_ms(ms);
    return (vs_track_hits(T) - h) & 255u;
}

static void tick(unsigned ms)                   /* with the control loop running */
{
    static uint32_t now = 1000;
    for (unsigned k = 0; k < ms; k += 3) { now += 3; vs_lfo_tick(now); vs_locks_prepare(); run_ms(3); }
}

int main(void)
{
    char txt[8];
    uint8_t own[VS_NPARAM], teeth[VS_NPARAM];
    vs_engine_init(); vs_engine_load_stock(VS_IRON); vs_engine_apply_all();
    struct vs_state *s = vs_state();
    memcpy(own, s->param[T], sizeof own);
    vs_trigger(T, 127);
    CHECK(hits_of(8000) == 1, "STMP's own sound: one hit is one hit");

    /* up through the types, as the knob goes */
    for (int k = 0; k < 3 && s->param[T][VS_NZTYPE] != VS_TEETH; ++k) {
        memcpy(own, s->param[T], sizeof own);           /* as it was a click before TEETH */
        vs_param_set(T, VS_NZTYPE, own[VS_NZTYPE] + 43);
    }
    vs_param_format(T, VS_NZTYPE, txt);
    CHECK(!strcmp(txt, "TEETH"), "the last type is TEETH");
    vs_param_set(T, VS_NZTYPE, s->param[T][VS_NZTYPE] + 43);
    CHECK(s->param[T][VS_NZTYPE] == VS_TEETH, "TEETH stays put at the end of the knob");

    for (int k = 0; k < 20; ++k) {
        vs_trigger(T, 127);
        CHECK(hits_of(9000) == 45, "one hit plays the 45-hit phrase");
        CHECK(run_ms(3000) < 8388608 / 1000, "and then goes quiet");
    }
    /* a hit during the phrase starts it over */
    vs_trigger(T, 127); run_ms(500); vs_trigger(T, 127);
    CHECK(hits_of(9000) == 45, "a new hit starts the phrase over");
    /* MUTE ends it */
    vs_trigger(T, 127); run_ms(200); s->mute |= 1u << T;
    CHECK(hits_of(9000) <= 1, "MUTE ends the phrase");
    s->mute = 0;
    /* STOP ends it */
    s->pattern[0].length[T] = 64; memset(s->pattern[0].steps[T], 0, VS_MAX_STEPS); s->pattern[0].steps[T][0] = VS_STEP_ON;
    vs_transport(1); CHECK(hits_of(1000) > 3, "the sequencer sets it off"); vs_transport(0); run_ms(300);
    CHECK(hits_of(5000) == 0, "STOP ends the phrase");

    /* a rolled step takes just that many bites */
    s->pattern[0].steps[T][0] = VS_STEP_ON | (3u << 2);
    vs_transport(1); CHECK(hits_of(5000) == 4, "a roll of 4 is 4 bites"); vs_transport(0); run_ms(300);

    /* down again: the sound from before, and TEETH keeps its edits */
    vs_param_set(T, VS_TUNE, 70); memcpy(teeth, s->param[T], sizeof teeth);
    vs_key_step(1);
    vs_param_set(T, VS_NZTYPE, s->param[T][VS_NZTYPE] - 43);
    CHECK(!memcmp(own, s->param[T], sizeof own), "turning back restores STMP's sound");
    vs_param_set(T, VS_NZTYPE, 127);
    CHECK(!memcmp(teeth, s->param[T], sizeof teeth), "TEETH keeps its edits");
    /* a project loaded with TEETH on can still be turned away from it */
    vs_engine_apply_all();
    vs_param_set(T, VS_NZTYPE, s->param[T][VS_NZTYPE] - 43);
    CHECK(s->param[T][VS_NZTYPE] != VS_TEETH, "a loaded TEETH can be left");
    vs_param_set(T, VS_NZTYPE, 127);
    CHECK(s->param[T][VS_NZTYPE] == VS_TEETH, "and found again");

    /* every pattern has its own: TEETH here, not there, and its own way back */
    vs_engine_load_stock(VS_IRON); vs_engine_apply_all();
    for (unsigned q = 0; q < 3; ++q) {
        memset(s->pattern[q].steps[T], 0, VS_MAX_STEPS);
        vs_pattern_select(q); tick(50);
        vs_param_set(T, VS_TUNE, 20 + (int)q);
        if (q != 1) vs_param_set(T, VS_NZTYPE, 127);
    }
    for (unsigned q = 0; q < 3; ++q) {
        vs_pattern_select(q); tick(50); vs_param_format(T, VS_NZTYPE, txt);
        CHECK(!strcmp(txt, "TEETH") == (q != 1), "TEETH stays in its pattern");
        vs_trigger(T, 127); CHECK(hits_of(9000) == (q != 1 ? 45 : 1), "and only plays there");
    }
    vs_pattern_select(0); tick(50); vs_trigger(T, 127); tick(100);
    vs_pattern_select(1); tick(50); CHECK(hits_of(5000) == 0, "another pattern without TEETH ends the phrase");
    for (unsigned q = 0; q < 3; q += 2) {
        vs_pattern_select(q); tick(50); vs_param_set(T, VS_NZTYPE, VS_TEETH - 43);
        CHECK(s->param[T][VS_TUNE] == 20 + q, "back to this pattern's own STMP");
    }

    /* an older save with the knob right up */
    vs_engine_load_stock(VS_IRON); s->param[T][VS_NZTYPE] = 127; vs_engine_apply_all();
    vs_param_format(T, VS_NZTYPE, txt);
    CHECK(!strcmp(txt, "RING"), "an older save's 127 is still RING");
    vs_trigger(T, 127); CHECK(hits_of(3000) == 1, "and still one hit");
    /* other drums never get it */
    vs_param_set(0, VS_NZTYPE, 127); vs_param_format(0, VS_NZTYPE, txt);
    CHECK(!strcmp(txt, "RING"), "KICK has no TEETH");
    if (fails) return 1;
    printf("teeth: all checks passed\n");
    return 0;
}
