/* Host test: drive the UI through a simulated panel and dump each screen as
 * raw RGBA (240x240) for inspection. */
#include <stdio.h>
#include <string.h>
#include "../engine/vs_engine.h"
#include "../ui/vs_ui.h"
#include "../ui/vs_gfx.h"

static uint32_t now;
static struct vs_input in;
static int32_t audio[256];

static void tick_ms(unsigned ms)
{
    /* ~2.9 ms per audio block */
    for (unsigned t = 0; t < ms; t += 3) {
        vs_render(audio, 128); now += 3;
        if (t % 33u == 0) vs_ui_draw(now);   /* keep animations running as on hardware */
    }
}
static void step(void) { vs_ui_update(&in, now); memset(in.enc, 0, sizeof in.enc); tick_ms(30); }
static void press_button(int b) { in.buttons |= 1u << b; step(); in.buttons &= ~(1u << b); step(); }
static void dump(const char *name)
{
    vs_ui_draw(now);
    char path[128]; snprintf(path, sizeof path, "build/screen_%s.rgba", name);
    FILE *f = fopen(path, "wb");
    uint8_t row[VS_W * 4];
    for (int y = 0; y < VS_H; ++y) { vs_gfx_row_rgba(y, row); fwrite(row, 1, sizeof row, f); }
    fclose(f);
}
static int fake_save(void) { return 0; }
static struct vs_state fake_slot[VS_SLOTS]; static int fake_used[VS_SLOTS];
static int fake_slot_save(unsigned i) { vs_state()->slot = (uint8_t)i; fake_slot[i] = *vs_state(); fake_used[i] = 1; return 0; }
static int fake_slot_load(unsigned i) { if (!fake_used[i]) return -1; *vs_state() = fake_slot[i]; vs_engine_apply_all(); return 0; }
static int fake_slot_erase(unsigned i) { fake_used[i] = 0; return 0; }
static int fake_slot_info(unsigned i, char name[13])
{
    if (!fake_used[i]) { name[0] = 0; return 0; }
    for (int k = 0; k < 12; ++k) name[k] = fake_slot[i].name[k];
    name[12] = 0; return 1;
}

/* a name of two words, not one the list has */
static int named(void)
{
    const char *n = vs_state()->name; int gap = 0, i = 0;
    while (i < 12 && n[i] >= 'A') ++i;
    if (i < 3 || i > 5 || n[i] != ' ') return 0;
    for (gap = i++; i < 12 && n[i] >= 'A'; ++i) { }
    if (i - gap < 5) return 0;
    for (; i < 12; ++i) if (n[i] != ' ') return 0;
    for (i = 0; i < VS_SLOTS; ++i) if (fake_used[i] && !memcmp(fake_slot[i].name, n, 12)) return 0;
    return 1;
}
static int link_on; static int fake_link(int go) { link_on ^= go; return link_on * 2; }

int main(void)
{
    vs_engine_init(); vs_engine_load_stock(3); vs_engine_apply_all();
    fake_used[0] = 1; fake_slot[0] = *vs_state(); for (int k = 0; k < 12; ++k) fake_slot[0].name[k] = "GRINDER     "[k];
    fake_used[7] = 1; fake_slot[7] = *vs_state(); for (int k = 0; k < 12; ++k) fake_slot[7].name[k] = "RUST CHAPEL "[k];
    struct vs_ui_hooks h = { fake_save, fake_slot_save, fake_slot_load, fake_slot_erase, fake_slot_info, fake_link };
    vs_ui_init(&h);
    in.knob = 600; in.battery = 600;     /* about 3 of 4 bars */
    step();
    /* boot sequence: draw every frame so the fire evolves as on hardware */
    const struct { uint32_t at; const char *name; } boots[] = {
        { 1000, "boot_a" }, { 1600, "boot_b" }, { 2150, "boot_c" }, { 2600, "boot_d" }, { 3600, "boot_e" }, { 6200, "boot_f" }, { 9500, "boot_g" } };
    unsigned bi = 0;
    for (now = 0; now <= 9600; now += 33) {
        vs_ui_draw(now);
        if (bi < 7 && now >= boots[bi].at) { dump(boots[bi].name); ++bi; }
    }
    now = 9700; step();
    press_button(VS_B_PLAY);
    tick_ms(1800);
    dump("seq");
    press_button(VS_B_ENV);              /* sound: BODY */
    tick_ms(400); dump("sound_body");
    press_button(VS_B_ENV); in.enc[2] = 70; step(); tick_ms(300); dump("sound_shape");
    press_button(VS_B_ENV); press_button(VS_B_ENV); press_button(VS_B_ENV); press_button(VS_B_ENV); /* SHAPE -> DIRT */
    in.enc[3] = 1; step();               /* TYPE -> HARD */
    in.enc[4] = 60; step();              /* SHAPE: dead zone */
    tick_ms(400); dump("sound_dirt");
    in.enc[3] = 1; step(); in.enc[4] = -20; step(); in.enc[2] = 30; step();   /* FOLD, more drive */
    tick_ms(200); dump("sound_fold");
    press_button(VS_B_ENV);              /* GRIT */
    in.enc[2] = 90; step();              /* bits */
    tick_ms(200); dump("sound_grit");
    press_button(VS_B_FX); press_button(VS_B_FX); press_button(VS_B_FX); press_button(VS_B_FX); /* M.DIRT */
    tick_ms(300); dump("fx_mdirt");
    press_button(VS_B_FX); press_button(VS_B_FX); tick_ms(300); dump("fx_shatter");
    in.enc[3] = 5; step();                       /* K2 on SHATTER: CRUSH, kept apart from the master settings */
    {   int c = vs_mparam_get(VS_M_SHCRUSH);
        if (c <= 80 || vs_state()->shatter[vs_state()->current][1] != c) { printf("FAIL: SHATTER page K2 (%d)\n", c); return 1; } }
    /* FX + black keys: SHATTER; the page stays where it was, before and after */
    press_button(VS_B_SEQ);
    in.buttons = 1u << VS_B_FX; step(); in.keys = 1u << 3; step(); in.buttons = 0; step(); tick_ms(400); dump("shatter");
    {   uint8_t led[41]; vs_ui_leds(led); if (!led[VS_B_SEQ] || led[VS_B_FX]) { printf("FAIL: FX + black key left the grid\n"); return 1; } }
    in.keys = 0; step(); dump("shatter_off");
    /* PIPE's own pages */
    in.keys = 1u << 5; step(); in.keys = 0; step(); press_button(VS_B_ENV);
    press_button(VS_B_ENV); press_button(VS_B_ENV);       /* GRIT + 2 pages = OUT, then the first */
    dump("metal_a"); press_button(VS_B_ENV); dump("metal_b"); press_button(VS_B_ENV); dump("metal_c");
    in.keys = 1u << 1; step(); in.keys = 0; step();
    press_button(VS_B_GLO);
    tick_ms(300); dump("glo");
    /* live mode + mute + accent edit on SEQ */
    press_button(VS_B_SEQ);
    press_button(VS_B_REC);
    in.buttons |= 1u << VS_B_EDIT; in.keys |= 1u << 5; step(); in.keys = 0; step(); in.buttons = 0; step(); /* mute CLNG */
    tick_ms(200); dump("seq_live");
    /* easter eggs: all three performance keys, pattern 13 */
    in.keys = (1u << 20) | (1u << 22) | (1u << 25); step(); tick_ms(300); dump("egg_seam"); in.keys = 0; step();
    in.buttons = 1u << VS_B_HOME; in.keys = 1u << 21; step(); in.keys = 0; step(); in.buttons = 0; step();
    tick_ms(600); dump("egg_13");
    /* FILES page: rename and save. No slot is this project's yet, so the first SAVE moves to an empty one */
    press_button(VS_B_SEQ);
    press_button(VS_B_SAVE);                    /* opens FILES */
    in.enc[5] = 3; step();                      /* first letter: U -> X */
    press_button(VS_B_SAVE); press_button(VS_B_SAVE);   /* and the second stores */
    if (!fake_used[1]) { printf("FAIL: SAVE, SAVE, SAVE did not save\n"); return 1; }
    tick_ms(300); dump("files");
    /* The Usher's room: HOME while the beat plays; capture a few moments */
    press_button(VS_B_SEQ); press_button(VS_B_HOME);
    tick_ms(700); dump("room_a");
    tick_ms(230); dump("room_b");
    tick_ms(410); dump("room_c");
    tick_ms(2200); dump("room_d");             /* the man in the well is up */
    tick_ms(5200); dump("room_e");
    /* BLuDGEON on HOME: K1 drive, K2 crush, K3 snarl on the whole mix */
    {   struct vs_state *s = vs_state();
        int d0 = s->mparam[VS_M_DRIVE];
        in.enc[2] = 3; step(); in.enc[3] = 3; step(); in.enc[4] = 3; step();
        if (s->mparam[VS_M_DRIVE] <= d0 || !s->mparam[VS_M_BITS] || !s->mparam[VS_M_SHAPE]) { printf("FAIL: BLuDGEON knobs\n"); return 1; }
        for (int i = 0; i < 12; ++i) { in.enc[2] = 4; in.enc[3] = 4; in.enc[4] = 4; step(); }
        tick_ms(200); dump("room_bludgeon");
        s->mparam[VS_M_DRIVE] = (uint8_t)d0; s->mparam[VS_M_BITS] = 0; s->mparam[VS_M_SHAPE] = 0; vs_engine_apply_all();
    }
    /* SCL tap: BASS; ARP tap: MIXER (K1 nudges the kick) */
    press_button(VS_B_HOME); press_button(VS_B_SCL);
    in.enc[2] = 20; step(); tick_ms(300); dump("bass");
    press_button(VS_B_ARP);
    in.enc[3] = -10; step(); tick_ms(300); dump("mixer");
    /* SCL held with a step key still sets the length, and does not open BASS */
    press_button(VS_B_SEQ);
    in.buttons = 1u << VS_B_SCL; in.keys = 1u << 4; step(); in.keys = 0; step(); in.buttons = 0; step();
    { int got = 0; for (int t = 0; t < 8; ++t) got |= vs_state()->pattern[vs_state()->current].length[t] == 3;
      if (!got) { printf("FAIL: SCL+step length\n"); return 1; } }
    { uint8_t led[41]; vs_ui_leds(led); if (led[VS_B_SCL]) { printf("FAIL: SCL hold opened BASS\n"); return 1; } }
    /* hold a step on the PIPE track and turn K1: it gets a note and stays on */
    in.keys = 1u << 5; step(); vs_ui_update(&in, now);                      /* track 3 (PIPE) */
    in.keys = 0; step();
    in.keys = 1u << 14; step();                                             /* white key 9: step 9 */
    in.enc[5] = 3; step(); in.enc[5] = 1; step(); in.enc[5] = 1; step();
    in.enc[2] = 8; step(); in.enc[2] = 0; dump("note_edit");      /* K1 on SEQ: lock DRIVE */
    in.keys = 0; step();
    {   struct vs_pattern *pp = &vs_state()->pattern[vs_state()->current];
        int found = 0;
        for (int k = 0; k < 64; ++k) if ((pp->steps[2][k] & VS_STEP_ON) && (pp->steps[2][k] >> 4) >= 3) found = 1;
        if (!found) { printf("FAIL: held step note edit\n"); return 1; } }
    if (vs_lock_count(vs_state()->current) != 1) { printf("FAIL: K1 on a held step locks DRIVE\n"); return 1; }
    /* LFO held alone: Possession, then everything exactly as it was */
    {   static uint8_t before[8 * VS_NPARAM]; uint8_t mb[VS_NMPARAM];
        memcpy(before, vs_state()->param, sizeof before); memcpy(mb, vs_state()->mparam, sizeof mb);
        press_button(VS_B_PLAY);
        in.buttons = 1u << VS_B_LFO; step(); tick_ms(300); step(); tick_ms(600); step(); dump("possessed");
        { uint8_t led[41]; vs_ui_leds(led); if (!led[VS_B_LFO] && !led[VS_B_LFO]) {} }
        in.buttons = 0; step();
        if (memcmp(before, vs_state()->param, sizeof before) || memcmp(mb, vs_state()->mparam, sizeof mb)) { printf("FAIL: possession did not restore\n"); return 1; }
        press_button(VS_B_HOME); in.buttons = 1u << VS_B_LFO; step(); tick_ms(300); step(); tick_ms(600); step(); dump("room_possessed");
        in.buttons = 0; step(); }
    /* LFO tap: the track's LFOs. K1 picks a destination, K3 gives it depth; it moves the
     * sound without changing the setting; a second tap goes to LFO 2 */
    press_button(VS_B_LFO);
    {   uint8_t before[VS_NPARAM]; int t = 0;
        in.keys = 1u << 1; step(); in.keys = 0; step();               /* KICK */
        memcpy(before, vs_state()->param[t], sizeof before);
        in.enc[2] = 2; step(); in.enc[4] = 30; step(); in.enc[5] = 1; step();
        tick_ms(1200); dump("lfo");
        const uint8_t *l = vs_state()->lfo[t][0];
        if (l[0] != 1 || l[2] <= 64 || l[3] != 1) { printf("FAIL: LFO settings (%d %d %d)\n", l[0], l[2], l[3]); return 1; }
        if (memcmp(before, vs_state()->param[t], sizeof before)) { printf("FAIL: LFO changed the settings\n"); return 1; }
        int lo = 999, hi = -999;
        for (int k = 0; k < 60; ++k) { tick_ms(40); vs_ui_update(&in, now); int v = vs_lfo_value(0, 0); if (v < lo) lo = v; if (v > hi) hi = v; }
        if (hi - lo < 200) { printf("FAIL: LFO does not move (%d..%d)\n", lo, hi); return 1; }
        press_button(VS_B_LFO); dump("lfo2");
        vs_state()->lfo[t][0][0] = 0; }
    press_button(VS_B_SEQ);
    /* EDIT held on the grid shows its combos; EDIT + OCT- twice clears the track */
    in.buttons = 1u << VS_B_EDIT; step(); dump("seq_edit");
    {   int t = vs_state()->current, tr = 0, before = 0;
        vs_state()->pattern[t].steps[tr][0] = vs_state()->pattern[t].steps[tr][20] = VS_STEP_ON;
        for (int i = 0; i < VS_MAX_STEPS; ++i) before += vs_state()->pattern[t].steps[tr][i] & VS_STEP_ON;
        in.buttons |= 1u << VS_B_OCT_DOWN; step(); in.buttons &= ~(1u << VS_B_OCT_DOWN); step();
        int mid = 0; for (int i = 0; i < VS_MAX_STEPS; ++i) mid += vs_state()->pattern[t].steps[tr][i] & VS_STEP_ON;
        in.buttons |= 1u << VS_B_OCT_DOWN; step(); in.buttons &= ~(1u << VS_B_OCT_DOWN); step();
        int after = 0; for (int i = 0; i < VS_MAX_STEPS; ++i) after += vs_state()->pattern[t].steps[tr][i] & VS_STEP_ON;
        if (!before || mid != before || after) { printf("FAIL: EDIT + OCT- twice clears the track (%d %d %d)\n", before, mid, after); return 1; } }
    in.buttons = 0; step();
    /* GLO twice: SONG. Add an entry, set its bars, song mode on */
    press_button(VS_B_GLO); press_button(VS_B_GLO);
    {   int before = vs_state()->song_len;
        in.keys = 1u << 0; step(); in.keys = 0; step();                 /* key 1: ADD */
        in.enc[4] = 2; step(); in.enc[4] = 0;                            /* K3: bars + */
        in.keys = 1u << 4; step(); in.keys = 0; step();                 /* key 3: SONG MODE */
        if (vs_state()->song_len != before + 1 || !vs_state()->song_on) { printf("FAIL: SONG page add / mode\n"); return 1; } }
    tick_ms(300); dump("song");
    press_button(VS_B_GLO);
    /* EDIT + GLO: the link on and off, the page and the keyboard left alone */
    press_button(VS_B_SEQ); in.buttons = 1u << VS_B_EDIT; step(); vs_ui_draw(now); dump("edit_help");
    press_button(VS_B_GLO); int was = link_on; tick_ms(60); dump("linked");
    press_button(VS_B_GLO); in.buttons = 0; step();
    {   uint8_t led[41]; vs_ui_leds(led);
        if (!was || link_on || led[VS_B_GLO] || led[VS_B_EDIT]) { printf("FAIL: EDIT + GLO switches the link\n"); return 1; } }
    press_button(VS_B_GLO); if (link_on) { printf("FAIL: GLO alone leaves the link\n"); return 1; }
    /* Audition: stopped, a track key on a sound page plays the track; on the grid it only selects */
    {   uint8_t led[41]; vs_ui_leds(led); if (led[VS_B_REC]) press_button(VS_B_REC);
        if (vs_running()) press_button(VS_B_PLAY);
        vs_state()->mute = 0;
        tick_ms(3000);
        int32_t pk[2];
        for (int view = 0; view < 2; ++view) {
            press_button(view ? VS_B_ENV : VS_B_SEQ);
            tick_ms(1500);
            in.keys = 1u << 1; vs_ui_update(&in, now); in.keys = 0; vs_ui_update(&in, now);   /* black key 1: KICK */
            pk[view] = 0;
            for (int blk = 0; blk < 100; ++blk) {
                vs_render(audio, 128);
                for (int i = 0; i < 256; ++i) { int32_t a = audio[i] < 0 ? -audio[i] : audio[i]; if (a > pk[view]) pk[view] = a; }
            }
        }
        if (vs_running() || pk[0] != 0 || pk[1] == 0) { printf("FAIL: audition (grid %ld, sound page %ld)\n", (long)pk[0], (long)pk[1]); return 1; } }
    /* Hold step 1, tap step 5: step 1 (with its lock) is pasted onto step 5. ARP + black key solos */
    press_button(VS_B_SEQ);
    {   struct vs_state *st = vs_state(); int c = st->current, t = 0;
        for (int i = 0; i < VS_MAX_STEPS; ++i) st->pattern[c].steps[t][i] = 0;
        vs_lock_clear(c, 0xff, 0);
        st->pattern[c].steps[t][0] = VS_STEP_ON | VS_STEP_ACCENT | (3u << 4);
        vs_lock_set(c, 0, 0, VS_DRIVE, 99);
        in.keys = 1u << 0; step(); dump("step_held");
        in.keys |= 1u << 7; step(); in.keys = 1u << 0; step(); in.keys = 0; step();
        if (st->pattern[c].steps[t][4] != st->pattern[c].steps[t][0] || vs_lock_get(c, 4, 0, VS_DRIVE) != 99 || !(st->pattern[c].steps[t][0] & VS_STEP_ON)) {
            printf("FAIL: copy and paste a step (%d %d)\n", st->pattern[c].steps[t][4], vs_lock_get(c, 4, 0, VS_DRIVE)); return 1; }
        st->mute = 0;
        in.buttons = 1u << VS_B_ARP; in.keys = 1u << 5; step(); in.keys = 0; step(); dump("solo"); in.buttons = 0; step();
        if (st->mute != (uint8_t)~(1u << 2)) { printf("FAIL: solo PIPE (%02x)\n", st->mute); return 1; }
        in.buttons = 1u << VS_B_ARP; in.keys = 1u << 5; step(); in.keys = 0; step(); in.buttons = 0; step();
        if (st->mute != 0) { printf("FAIL: unsolo (%02x)\n", st->mute); return 1; } }
    /* FILES key 4 twice: a new, empty project */
    press_button(VS_B_SAVE);
    in.keys = 1u << 6; step(); in.keys = 0; step(); in.keys = 1u << 6; step(); in.keys = 0; step();
    {   int hits = 0;
        for (int q = 0; q < VS_PATTERNS; ++q) for (int t = 0; t < VS_TRACKS; ++t) for (int i = 0; i < VS_MAX_STEPS; ++i)
            hits += vs_state()->pattern[q].steps[t][i] & VS_STEP_ON;
        if (hits || !named() || vs_state()->song_len) { printf("FAIL: NEW PROJECT (%d hits)\n", hits); return 1; } }
    {   /* ...with the tame kit: no FX sends, no ducking but under the KICK, no crush, no master dirt */
        struct vs_state *st = vs_state();
        for (int t = 0; t < VS_TRACKS; ++t)
            if (st->param[t][VS_CHO] || st->param[t][VS_DLY] || st->param[t][VS_VRB] || !st->param[t][VS_DUCK] != (t != 0) ||
                st->param[t][VS_BITS] || st->param[t][VS_RATE] || st->lfo[t][0][0] || st->lfo[t][1][0]) {
                printf("FAIL: NEW PROJECT kit, track %d\n", t); return 1; }
        if (st->fx_on || st->mparam[VS_M_DRIVE] || vs_lock_count(0)) { printf("FAIL: NEW PROJECT master\n"); return 1; } }
    tick_ms(300); dump("files_new");
    /* SELECT on the sound page turns the pages (K1 then edits the next page's first entry), not the track */
    press_button(VS_B_SEQ);
    in.keys = 1u << 1; step(); in.keys = 0; step();       /* KICK */
    press_button(VS_B_ENV);
    {   struct vs_state *st = vs_state(); int p1 = -1, p2 = -1;
        for (int p = 0; p < VS_NPARAM; ++p) st->param[0][p] = 64;
        in.enc[2] = 1; step();
        for (int p = 0; p < VS_NPARAM; ++p) if (st->param[0][p] != 64) p1 = p;
        for (int p = 0; p < VS_NPARAM; ++p) st->param[0][p] = 64;
        in.enc[0] = 1; step(); in.enc[2] = 1; step();
        for (int p = 0; p < VS_NPARAM; ++p) if (st->param[0][p] != 64) p2 = p;
        if (p1 < 0 || p2 != (p1 + 4) % VS_NPARAM) { printf("FAIL: SELECT turns the sound pages (%d -> %d)\n", p1, p2); return 1; }
        in.enc[0] = -1; step(); }
    printf("ok\n");
    /* the stock projects: whole, first in the list, not cleared, and a save on one goes to the first empty slot, and asks */
    memset(fake_used, 0, sizeof fake_used); fake_used[0] = fake_used[11] = 1; fake_slot[11] = fake_slot[0];
    vs_state()->slot = 0xff; press_button(VS_B_SEQ); press_button(VS_B_SAVE);
    /* FILES opens where it was left: back to the first one */
    for (int i = 0; i < VS_SLOTS + VS_STOCKS && memcmp(vs_state()->name, vs_stock_name(0), VS_NAME_LEN); ++i) { in.enc[2] = -1; step(); in.keys = 1u << 0; step(); in.keys = 0; step(); }
    vs_state()->slot = 0xff;
    for (unsigned i = 0; i < VS_STOCKS; ++i) {
        struct vs_state *st = vs_state();
        in.keys = 1u << 0; step(); in.keys = 0; step();
        if (st->slot != 0xff || memcmp(st->name, vs_stock_name(i), VS_NAME_LEN)) { printf("FAIL: stock %u: %.12s in %u\n", i, st->name, st->slot); return 1; }
        for (unsigned q = 0; q < 8; ++q) {
            unsigned hits = 0;
            for (unsigned t = 0; t < VS_TRACKS; ++t) for (unsigned k = 0; k < st->pattern[q].length[t]; ++k) hits += st->pattern[q].steps[t][k] & VS_STEP_ON;
            for (unsigned t = 0; i && hits && t < VS_TRACKS; ++t)
                if (st->pattern[q].length[t] != 64) { printf("FAIL: stock %u pattern %u track %u is %u steps\n", i, q + 1, t + 1, st->pattern[q].length[t]); return 1; }
            if (!hits != (q >= (i < 3 ? 3u : 2u))) { printf("FAIL: stock %u pattern %u has %u hits\n", i, q + 1, hits); return 1; }
        }
        for (unsigned q = 0; q < VS_PATTERNS; ++q) for (unsigned k = 0; k < VS_LOCKS; ++k) {
            const struct vs_lock l = st->lock[q][k];
            if (l.step != 0xff && (l.step >= st->pattern[q].length[l.track] || !(st->pattern[q].steps[l.track][l.step] & VS_STEP_ON))) {
                printf("FAIL: stock %u pattern %u locks track %u step %u, which plays nothing\n", i, q + 1, l.track + 1, l.step + 1); return 1; }
        }
        if (i == 0) { tick_ms(1500); dump("files_stock"); }
        in.keys = 1u << 4; step(); in.keys = 0; step(); in.keys = 1u << 4; step(); in.keys = 0; step();
        in.keys = 1u << 2; step(); in.keys = 0; step();
        if (fake_used[1 + i]) { printf("FAIL: saved stock %u without asking\n", i); return 1; }
        in.keys = 1u << 2; step(); in.keys = 0; step();
        if (!fake_used[1 + i] || st->slot != 1 + i) { printf("FAIL: stock %u did not save in slot %u\n", i, i + 2); return 1; }
        for (unsigned k = 0; k < VS_STOCKS; ++k) { in.enc[2] = -1; step(); }   /* from its slot to the next stock project */
    }
    /* an old save in slot 12, where a stock project was, is still there */
    vs_state()->slot = 11; press_button(VS_B_SEQ); press_button(VS_B_SAVE);
    in.keys = 1u << 0; step(); in.keys = 0; step();
    if (memcmp(vs_state()->name, fake_slot[11].name, VS_NAME_LEN)) { printf("FAIL: slot 12 did not load\n"); return 1; }
    press_button(VS_B_SEQ);
    if (!vs_running()) press_button(VS_B_PLAY);
    {   /* the pictures on all six pages, every knob at each end and between, drawn under ASan */
        struct vs_state keep = *vs_state();
        press_button(VS_B_FX);                    /* the page it was last on: SHATTER */
        for (int pg = 0; pg < 6; ++pg) {
            press_button(VS_B_FX);
            static const char *const nm[6] = { "fx_chorus", "fx_delay", "fx_reverb", "fx_mdirt_live", "fx_output", "fx_shatter_live" };
            for (int c = 0; c < 81; ++c) {
                for (int k = 0, w = c; k < 4; ++k, w /= 3)
                    vs_mparam_set((unsigned)(pg < 5 ? pg * 4 + k : VS_M_SHSIZE + k), w % 3 * 127 / 2);
                tick_ms(66);
            }
            *vs_state() = keep; vs_engine_apply_all(); tick_ms(900); dump(nm[pg]);
        }
    }
    /* EDIT + SAVE twice, anywhere: a new project with a name; SAVE twice puts it in the first empty slot */
    {   struct vs_state *st = vs_state(); int vox = 0, other = 0; char was[12];
        memset(fake_used, 0, sizeof fake_used);
        for (int n = 0; n < 200; ++n) {
            tick_ms(37 + n % 91); press_button(n & 1 ? VS_B_HOME : VS_B_ENV); st->pattern[0].steps[0][0] = VS_STEP_ON; memcpy(was, st->name, 12);
            in.buttons = 1u << VS_B_EDIT; step(); in.buttons |= 1u << VS_B_SAVE; step(); in.buttons = 1u << VS_B_EDIT; step();
            if (!st->pattern[0].steps[0][0] || memcmp(was, st->name, 12)) { printf("FAIL: EDIT + SAVE did not ask\n"); return 1; }
            in.buttons |= 1u << VS_B_SAVE; step(); in.buttons = 0; step();
            if (st->pattern[0].steps[0][0] || !named() || st->slot != 0xff) { printf("FAIL: EDIT + SAVE twice: %.12s\n", st->name); return 1; }
            if (memcmp(st->name, "VOX ", 4)) ++other; else ++vox;
            if (n == 0) dump("new_project");
            if (n < VS_SLOTS) { press_button(VS_B_SAVE); press_button(VS_B_SAVE); if (!fake_used[n] || st->slot != n) { printf("FAIL: SAVE twice did not save new project %d\n", n + 1); return 1; } }
        }
        press_button(VS_B_SAVE); memcpy(was, fake_slot[VS_SLOTS - 1].name, 12); press_button(VS_B_SAVE);
        if (memcmp(was, fake_slot[VS_SLOTS - 1].name, 12)) { printf("FAIL: every slot full: saved over one without asking\n"); return 1; }
        printf("new project names: %d with VOX, %d without; the last %.12s\n", vox, other, st->name);
        if (vox < 20 || other < 100) { printf("FAIL: the names do not vary\n"); return 1; } }
    return 0;
}
