/* Host test: every pattern has its own sound. An edit stays in its pattern;
 * while playing, tracks and effects all change on the pattern's first step,
 * without a click; a copy takes the sound along; no page holds it up. */
#include <stdio.h>
#include <string.h>
#include "../engine/vs_engine.c"
#include "../ui/vs_ui.h"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); ++fails; } } while (0)
static struct vs_input in; static uint32_t now = 10000; static int32_t b[256], last; static int jump, late, flips;
static uint8_t was;
static void ms(int n)                                    /* a control loop every third block, as slow as the FM-1's gets */
{
    for (int i = 0; i < n; i += 3) {
        vs_render(b, 128); now += 3;
        if (st.current != was) { was = st.current; ++flips; if (kit_now != was) ++late; }
        for (int k = 0; k < 256; k += 2) { int d = iabs(b[k] - last); if (d > jump) jump = d; last = b[k]; }
        if (i % 9 == 0) { vs_ui_update(&in, now); memset(in.enc, 0, sizeof in.enc); }
    }
}
static void tap(int x) { in.buttons = 1u << x; ms(27); in.buttons = 0; ms(27); }
static void pick(unsigned q) { vs_pattern_select(q); ms(30); }
static int32_t level(int v) { return v * v * 1040; }
static int saved(void) { return 0; }
int main(void)
{
    vs_engine_init(); vs_engine_new_project(); vs_engine_apply_all(); static const struct vs_ui_hooks hooks = { .save = saved }; vs_ui_init(&hooks); ms(30); tap(VS_B_SEQ);
    /* stopped: three patterns, three sounds */
    static const uint8_t lev[3] = { 20, 60, 110 }, size[3] = { 10, 60, 100 };
    for (unsigned q = 0; q < 3; ++q) {
        pick(q);
        vs_param_set(0, VS_LEVEL, lev[q]); vs_mparam_set(VS_M_RVSIZE, size[q]); vs_fx_route(q, 1);
        st.lfo[2][0][0] = 1; st.lfo[2][0][2] = (uint8_t)(40 + q);
        for (unsigned i = 0; i < 16; i += 4) st.pattern[q].steps[0][i] = VS_STEP_ON;
        ms(60);
    }
    vs_lock_set(1, 0, 0, VS_DECAY, 99);                       /* a lock on the first step of pattern 2 */
    for (unsigned q = 0; q < 3; ++q) {
        pick(q);
        CHECK(st.param[0][VS_LEVEL] == lev[q] && st.mparam[VS_M_RVSIZE] == size[q] && st.lfo[2][0][2] == 40 + q && st.fx_on == 1u << q,
              "pattern %u did not keep its sound", q + 1);
        CHECK(coef[0].level == level(lev[q]) && m.rv_fb == K_Q24(0.70) + size[q] * 36990, "pattern %u does not sound like itself", q + 1);
    }
    pick(3); CHECK(st.param[0][VS_LEVEL] == default_kit[0][VS_LEVEL] && !st.fx_on, "a pattern nobody touched changed");
    CHECK(vs_state_valid(&st), "the state is not valid");
    /* playing, by hand: on the step, not before, not after */
    pick(0); vs_mparam_set(VS_M_TEMPO, 200); vs_transport(1); ms(100); late = flips = 0;
    for (unsigned q = 1; q < 6; ++q) {
        vs_pattern_select(q % 3); ms(30); CHECK(coef[0].level == level(lev[(q - 1) % 3]), "it changed before the bar was over");
        ms(1300); CHECK(st.current == q % 3 && st.param[0][VS_LEVEL] == lev[q % 3], "pattern %u is not in", q % 3 + 1);
    }
    /* and in a song, a bar each, on the FILES page, while TEMPO moves */
    for (unsigned q = 0; q < 3; ++q) st.song[q] = (struct vs_song_step){ (uint8_t)q, 1 };
    st.song_len = 3; st.song_on = 1; vs_transport(0); ms(30); vs_transport(1); tap(VS_B_SAVE);
    int locked = 0;
    for (int i = 0; i < 24; ++i) {
        for (int k = 0; k < 50; ++k) {
            ms(9);
            if (voice[0].vc == &held_coef[0]) {
                ++locked; CHECK(voice[0].vc->level == level(lev[1]) && st.current == 1, "the locked step has another pattern's sound");
            }
        }
        vs_mparam_set(VS_M_TEMPO, 200 + i % 2 * 50);
    }
    printf("%d changes while playing, %d late, locks heard %s\n", flips, late, locked ? "yes" : "no");
    CHECK(flips > 12 && !late, "a sound came late");
    CHECK(locked, "a lock on a pattern's first step was not played");
    CHECK(m.step_q8 == 169344000u / st.mparam[VS_M_TEMPO], "TEMPO did not carry over");
    for (unsigned q = 0; q < 3; ++q) CHECK(q == kit_live || (st.kit[q].param[0][VS_LEVEL] == lev[q] && st.kit[q].fx[VS_M_RVSIZE] == size[q]), "the song moved pattern %u's settings", q + 1);
    tap(VS_B_SEQ); st.song_on = 0; vs_transport(0); ms(30); vs_transport(0); ms(300);
    /* no click: a low, dull pipe ringing across the change, loud to quiet, dry */
    vs_engine_new_project(); vs_engine_apply_all(); was = 0;
    for (unsigned q = 0; q < 2; ++q) {
        static const uint8_t pipe[][2] = { { VS_TUNE, 24 }, { VS_DECAY, 127 }, { VS_HOLD, 13 }, { VS_SUB, 0 }, { VS_SNAP, 20 }, { VS_INDEX, 127 }, { VS_FMDEC, 60 }, { VS_FDBK, 0 },
            { VS_NOISE, 0 }, { VS_CLICK, 0 }, { VS_DRIVE, 0 }, { VS_GATE, 0 } };
        pick(q); for (unsigned i = 0; i < sizeof pipe / sizeof pipe[0]; ++i) vs_param_set(2, pipe[i][0], pipe[i][1]);
        vs_param_set(2, VS_LEVEL, q ? 10 : 120);
    }
    /* struck on step 14, so it is ringing when the bar ends */
    pick(0); st.pattern[0].steps[2][13] = VS_STEP_ON; vs_transport(1); ms(100); vs_pattern_select(1);
    int normal = 0, loud = 0;
    while (st.current != 1) {
        jump = 0; vs_render(b, 128); now += 3;
        for (int k = 0; k < 256; k += 2) { int d = iabs(b[k] - last); if (d > jump) jump = d; last = b[k]; if (vs_track_position(2) >= 14 && iabs(last) > loud) loud = iabs(last); }
        if (vs_track_position(2) >= 14 && st.current != 1 && jump > normal) normal = jump;
        vs_lfo_tick(now);
    }
    printf("largest step between samples before the change %d, at it %d\n", normal, jump);
    CHECK(normal > 1000 && loud > 50000, "nothing was ringing to test the change with (%d)", normal);
    CHECK(jump < normal * 2, "the change clicks");
    vs_transport(0); ms(300);
    /* EDIT + OCT+ copies the sound with the pattern */
    vs_param_set(0, VS_LEVEL, 33); vs_mparam_set(VS_M_SHCRUSH, 99); in.buttons = 1u << VS_B_EDIT; ms(27); in.buttons |= 1u << VS_B_OCT_UP; ms(27); in.buttons = 0; ms(27);
    CHECK(st.shatter[2][1] == 99 && st.shatter[1][1] == 99 && st.shatter[3][1] != 99, "SHATTER is not the pattern's own, or was not copied");
    CHECK(st.kit[2].param[0][VS_LEVEL] == 33 && st.kit[3].param[0][VS_LEVEL] != 33, "the copy left the sound behind");
    /* the hands of the last pattern: a step held, CORRUPT's undo, and a copy from the last one */
    vs_engine_new_project(); vs_engine_apply_all(); ms(30); pick(0); if (vs_running()) { vs_transport(0); ms(30); }
    tap(VS_B_GLO); tap(VS_B_SEQ);
    st.pattern[0].steps[0][0] = st.pattern[1].steps[0][0] = VS_STEP_ON;
    in.keys = 1u; ms(27); pick(1); in.keys = 0; ms(27);
    CHECK(st.pattern[1].steps[0][0] & VS_STEP_ON, "a step held over the change is gone from the next pattern");
    memset(st.pattern[1].steps[0], 0x11, 16);
    pick(0); tap(VS_B_SCL); in.keys = 1u << 2; ms(27); in.keys = 0; ms(27); pick(1); in.keys = 1u << 2; ms(27); in.keys = 0; ms(27);
    int kept = 0; for (int i = 0; i < 16; ++i) kept += st.pattern[1].steps[0][i] == 0x11;
    CHECK(kept >= 8, "CORRUPT put one pattern's steps into another");
    pick(15); st.pattern[0].steps[0][5] = 0x51; in.buttons = 1u << VS_B_EDIT; ms(27); in.buttons |= 1u << VS_B_OCT_UP; ms(27); in.buttons = 0; ms(27);
    CHECK(st.pattern[0].steps[0][5] == 0x51, "a copy from pattern 16 went over pattern 1");
    /* another project: SOLO and the song's cursor are not carried into it */
    pick(0); st.mute = 2; in.buttons = 1u << VS_B_ARP; ms(27); in.keys = 1u << 1; ms(27); in.keys = in.buttons = 0; ms(27);
    st.song_len = 20; for (int i = 0; i < 20; ++i) st.song[i] = (struct vs_song_step){ 0, 1 };
    tap(VS_B_GLO); tap(VS_B_GLO); in.enc[2] = 1; for (int i = 0; i < 12; ++i) { in.enc[2] = 1; ms(9); }
    tap(VS_B_SAVE); in.keys = 1; ms(27); in.keys = 0; ms(27);        /* a stock project */
    const uint8_t mute = st.mute; st.song_len = 2; memset(st.song + 2, 0, sizeof st.song - 2 * sizeof st.song[0]);
    CHECK(!mute, "the stock project came in muted");
    tap(VS_B_GLO); tap(VS_B_GLO); in.keys = 1; ms(27); in.keys = 0; ms(27);
    CHECK(st.song_len == 3 && vs_state_valid(&st), "a song entry added after a load spoils the project: it could be saved but never loaded");
    in.buttons = 1u << VS_B_ARP; ms(27); in.keys = 1u << 1; ms(27); in.keys = 0; ms(27); in.keys = 1u << 1; ms(27); in.keys = in.buttons = 0; ms(27);
    CHECK(!st.mute, "SOLO off brought back the last project's mutes");
    if (fails) { printf("%d failed\n", fails); return 1; }
    puts("pattern sounds: all checks passed"); return 0;
}
