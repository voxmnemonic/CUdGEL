/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Velvet Static: panel logic and screens.
 * Look: black type on flat red, one thing per screen (drawn in vs_draw.h). */
#include "vs_ui.h"
#include "vs_gfx.h"
#include "../engine/vs_engine.h"

enum { VIEW_BOOT, VIEW_SEQ, VIEW_SOUND, VIEW_FX, VIEW_GLO, VIEW_FILE, VIEW_USHER, VIEW_BASS, VIEW_MIX, VIEW_LFO, VIEW_SONG, VIEW_KEY };

static const uint8_t white_keys[16] = { 0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26 };
static const uint8_t black_keys[11] = { 1,3,5,8,10,13,15,17,20,22,25 };
#define N_SOUND 9
#define N_FX 5
static const char *const sound_pages[N_SOUND] = { "BODY", "SHAPE", "FM", "NOISE", "HIT", "DIRT", "GRIT", "SEND", "OUT" };
static const char *const fx_pages[N_FX] = { "CHORUS", "DELAY", "REVERB", "M.DIRT", "OUTPUT" };

/* The Magic Maker's lines: all original. Up to three lines of 23 characters. */
static const char *const usher_lines[] = {
    "THE KICK REMEMBERS\nWHAT THE SNARE FORGOT.",
    "EVERY LOOP IS A DOOR.\nSOME OPEN INWARD.",
    "STATIC IS APPLAUSE\nFROM VERY FAR AWAY.",
    "THE METRONOME NEVER\nSLEEPS. NOR WILL YOU.",
    "I HEARD YOUR HATS\nFROM THE OTHER SIDE\nOF THE CURTAIN.",
    "DISTORTION IS HONESTY,\nTURNED UP.",
    "COUNT TO THIRTY-FOUR.\nTHEN COUNT AGAIN.",
    "THE MACHINE DREAMS\nIN SQUARE WAVES.",
    "SOMETHING IN THE\nREVERB IS LISTENING.",
    "THE FEEDBACK IS HUNGRY.\nDO NOT FEED IT.",
    "VELVET HIDES\nTHE WIRING.",
    "THE BASS ALREADY\nKNOWS HOW THIS ENDS.",
    "TURN IT UP UNTIL\nTHE ROOM ANSWERS.",
    "SWING IS A RUMOR THE\nGRID TELLS ABOUT\nITSELF.",
    "EVERY REST IS A HIT\nWAITING ITS TURN.",
    "THE SIXTEENTH STEP\nIS WHERE THEY KEEP\nTHE SECRETS.",
    "FOLD IT AGAIN.\nIT LIKES THAT.",
    "BITS FALL OFF THE\nSOUND LIKE OLD PAINT.",
    "THE SNARE HAS A\nSECOND SHADOW.",
    "KEEP TIME.\nTIME WILL NOT\nKEEP YOU.",
    "ALL GRIDS LEAD\nBACK HERE.",
    "THE TOM IS LATE\nON PURPOSE.",
};
#define N_LINES ((int)(sizeof usher_lines / sizeof usher_lines[0]))

static struct {
    int view, sound_page, fx_page, step_page, track, live;
    uint32_t prev_keys, prev_buttons;
    int knob_last, knob_init;
    char notice[32]; uint32_t notice_until;
    uint32_t boot_start, frame;
    struct vs_ui_hooks hooks;
    /* home-screen flavor */
    const char *line; uint32_t line_at; int line_next;
    uint32_t saved_at, loaded_at, stopped_at, seam_until;
    unsigned perf; int was_running, ever_played;
    /* FILES page */
    int file_cur, name_pos;
    int confirm_key; uint32_t confirm_until;           /* armed double-press action */
    char slot_name[VS_SLOTS][13]; uint8_t slot_used[VS_SLOTS], slots_known;
    /* SCL / ARP: a tap opens BASS / MIXER, held with a step key they edit */
    uint32_t scl_at, arp_at; uint8_t scl_used, arp_used;
    uint32_t edit_at; uint8_t edit_used, keys;          /* a tap of EDIT = KEYS mode */
    /* CORRUPT (the SCL page). One undo: the track as it was before
     * the last key's mutation; that key again restores it. */
    uint8_t cr_amount, cr_mode, cr_track, cr_len; int8_t cr_key;
    uint8_t cr_undo[VS_MAX_STEPS]; uint32_t cr_at, cr_rng;
    /* and the track as it was before the first mutation (key 16 restores it) */
    uint8_t cr_orig[VS_MAX_STEPS], cr_orig_track, cr_orig_pat, cr_orig_ok, cr_changed;
    /* EDIT + OCT-: the cleared track, so the same combo again brings it back */
    uint8_t clr_steps[VS_MAX_STEPS], clr_track, clr_pat; struct vs_lock clr_lock[VS_LOCKS]; uint32_t clr_until;
    /* a held step key: K1-K4 set its note; released untouched, an on step turns off */
    int hold_key, hold_step, hold_track; uint8_t hold_was_on, hold_edit;
    /* LFO: a tap opens the LFO page; held on its own, Possession (a glitching 1/16 beat repeat) */
    uint32_t lfo_at; uint8_t lfo_used, possessed; int lfo_page;
    uint32_t edit_down_at;                            /* EDIT held: the grid shows what it combines with */
    uint32_t follow_hold;                             /* LIVE: the grid follows the playhead, unless paged by hand */
    uint32_t enc_at[7]; int8_t enc_dir[7];            /* knob acceleration */
    int song_cur, song_top; uint8_t song_from;        /* SONG page: cursor, scroll, start entry */
    uint8_t knob_focus;                               /* the last of K1-K4 turned */
    uint8_t pick;                                     /* the entry K1 has picked */
    uint32_t knob_at;                                 /* when a knob last turned */
} ui;

/* Boot fire: third-resolution heat field (3x3 screen pixels per cell), 0..15 */
#define FIRE_W 80
#define FIRE_H 80
#define FIRE_S 3
#define fire vs_scratch      /* shared scratch: only the boot uses it */
_Static_assert(FIRE_W * FIRE_H <= VS_SCRATCH_BYTES, "fire grid exceeds scratch");
static uint32_t fire_step_at; static uint8_t fire_ready;

/* ------------------------------------------------------------------ */
static void scopy(char *d, const char *s, int max) { int i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; ++i; } d[i] = 0; }
static int slen(const char *s) { int n = 0; while (s[n]) ++n; return n; }
static void sint(char *o, int v, int width)
{
    char t[12]; int n = 0; unsigned u = (unsigned)(v < 0 ? -v : v);
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    while (n < width) t[n++] = '0';
    int k = 0; if (v < 0) o[k++] = '-';
    while (n) o[k++] = t[--n];
    o[k] = 0;
}
static void scat(char *d, const char *s, int max) { int n = slen(d); scopy(d + n, s, max - n); }

void vs_ui_notice(const char *text, uint32_t now, uint32_t ms)
{
    scopy(ui.notice, text, sizeof ui.notice);
    ui.notice_until = now + ms;
}

void vs_ui_init(const struct vs_ui_hooks *hooks)
{
    ui.confirm_key = -1; ui.hold_key = -1;
    ui.view = VIEW_BOOT;
    ui.track = 0;
    if (hooks) ui.hooks = *hooks;
    ui.boot_start = 0xffffffffu;
    ui.cr_amount = 4; ui.cr_key = -1;
}

static struct vs_pattern *pat(void) { struct vs_state *s = vs_state(); return &s->pattern[s->current]; }
static int track_len(int t) { int l = pat()->length[t]; return l ? l : 16; }

/* Stepped parameters move one option per detent. */
static int param_step(int p)
{
    switch (p) {
    case VS_DTYPE: return 22;
    case VS_RATIO: return ui.track == 6 ? 43 : 8;   /* 2OSC: WAVE 2 */
    case VS_CHOKE: return 32;
    case VS_NZTYPE: return 43;
    default: return 1;
    }
}
static int mparam_step(int p)
{
    switch (p) {
    case VS_M_DTYPE: return 22;
    case VS_M_DLTIME: return 11;
    default: return 1;
    }
}
static int snap(int v, int step) { return step > 1 ? (v / step) * step + step / 2 : v; }

/* GLO page and SEQ-page knobs: TEMPO, SWING, LENGTH, PATTERN */
static void glo_edit(int k, int d, uint32_t now)
{
    struct vs_state *s = vs_state();
    char b[24];
    switch (k) {
    case 0: vs_mparam_set(VS_M_TEMPO, s->mparam[VS_M_TEMPO] + d); break;
    case 1: vs_mparam_set(VS_M_SWING, s->mparam[VS_M_SWING] + d); break;
    case 2: {
        int l = track_len(ui.track) + d; if (l < 1) l = 1; if (l > VS_MAX_STEPS) l = VS_MAX_STEPS;
        pat()->length[ui.track] = (uint8_t)l;
        break;
    }
    case 3: {
        int target = (vs_pattern_pending() != 0xff ? (int)vs_pattern_pending() : s->current) + (d > 0 ? 1 : -1);
        if (target < 0) target = 0;
        if (target >= VS_PATTERNS) target = VS_PATTERNS - 1;
        vs_pattern_select((unsigned)target);
        scopy(b, vs_running() ? "QUEUED PATTERN " : "PATTERN ", sizeof b);
        char n[4]; sint(n, target + 1, 2); scat(b, n, sizeof b);
        vs_ui_notice(b, now, 900);
        break;
    }
    }
}

static void step_press(int i, uint32_t held, uint32_t now)
{
    struct vs_pattern *p = pat();
    int t = ui.track, s = ui.step_page * 16 + i;
    if (held & (1u << VS_B_EDIT)) {           /* EDIT + key: clear the step's locks */
        unsigned n = vs_lock_clear(vs_state()->current, (unsigned)s, (unsigned)t);
        vs_ui_notice(n ? "LOCKS CLEARED" : "NO LOCKS ON STEP", now, 900);
        return;
    }
    if (held & (1u << VS_B_HOME)) {           /* HOME + key: pattern */
        vs_pattern_select((unsigned)i);
        char b[24]; scopy(b, vs_running() ? "QUEUED PATTERN " : "PATTERN ", sizeof b);
        char n[4]; sint(n, i + 1, 2); scat(b, n, sizeof b);
        vs_ui_notice(b, now, 900);
        return;
    }
    if (held & (1u << VS_B_SCL)) {            /* SCL + key: length */
        ui.scl_used = 1;
        p->length[t] = (uint8_t)(s + 1);
        char b[24]; scopy(b, "LENGTH ", sizeof b); char n[4]; sint(n, s + 1, 1); scat(b, n, sizeof b);
        vs_ui_notice(b, now, 900);
        return;
    }
    if (s >= track_len(t)) { vs_ui_notice("PAST TRACK LENGTH", now, 900); return; }
    uint8_t v = p->steps[t][s];
    if (held & (1u << VS_B_LFO)) {            /* LFO + key: accent */
        ui.lfo_used = 1;
        v = (uint8_t)((v & VS_STEP_ACCENT) ? (v & ~VS_STEP_ACCENT) : (v | VS_STEP_ACCENT | VS_STEP_ON));
    } else if (held & (1u << VS_B_ARP)) {     /* ARP + key: ratchet 1..4 */
        ui.arp_used = 1;
        unsigned r = ((v >> 2) & 3u) + 1u; if (!(v & VS_STEP_ON)) r = 0;
        v = (uint8_t)((v & ~VS_STEP_RATCHET) | VS_STEP_ON | ((r & 3u) << 2));
        char b[16]; scopy(b, "RATCHET X", sizeof b); char n[3]; sint(n, (int)(r & 3u) + 1, 1); scat(b, n, sizeof b);
        vs_ui_notice(b, now, 700);
    } else {                                  /* plain: on now; off on release unless a note was set */
        ui.hold_key = i; ui.hold_step = s; ui.hold_track = t;
        ui.hold_was_on = (uint8_t)(v & VS_STEP_ON); ui.hold_edit = 0;
        v = (uint8_t)(v | VS_STEP_ON);
    }
    p->steps[t][s] = v;
}

/* ---------------- Possession (LFO held alone) ---------------- */
static void possess(int on, uint32_t now)
{
    if (on && !ui.possessed) vs_ui_notice("POSSESSED", now, 60000);
    else if (!on && ui.possessed) vs_ui_notice("", now, 0);
    ui.possessed = (uint8_t)on;
}

/* ---------------- SONG page ---------------- */
static void song_action(int key, uint32_t now)
{
    struct vs_state *s = vs_state();
    int c = ui.song_cur;
    if (key == 0) {                                   /* ADD: a copy of this entry after it */
        if (s->song_len >= VS_SONG_LEN) { vs_ui_notice("SONG FULL (64)", now, 1000); return; }
        struct vs_song_step e;
        if (s->song_len) e = s->song[c];
        else {                                         /* the first: this pattern, its longest track */
            int bars = 1;
            for (int t = 0; t < VS_TRACKS; ++t) { int b = (track_len(t) + 15) / 16; if (b > bars) bars = b; }
            e.pattern = s->current; e.bars = (uint8_t)bars;
        }
        int at = s->song_len ? c + 1 : 0;
        for (int i = s->song_len; i > at; --i) s->song[i] = s->song[i - 1];
        s->song[at] = e; ++s->song_len; ui.song_cur = at;
        vs_ui_notice("ADDED", now, 700);
    } else if (key == 1) {                            /* DELETE this entry */
        if (!s->song_len) return;
        for (int i = c; i + 1 < s->song_len; ++i) s->song[i] = s->song[i + 1];
        --s->song_len;
        if (ui.song_cur >= s->song_len && ui.song_cur) --ui.song_cur;
        vs_ui_notice("REMOVED", now, 700);
    } else if (key == 2) {                            /* SONG MODE on / off */
        s->song_on = !s->song_on;
        vs_ui_notice(s->song_on ? "SONG MODE ON" : "SONG MODE OFF", now, 1000);
    } else {                                          /* PLAY starts here */
        ui.song_from = (uint8_t)c; vs_song_from((unsigned)c);
        char b[24], n[4]; scopy(b, "PLAY STARTS AT ", sizeof b); sint(n, c + 1, 2); scat(b, n, sizeof b);
        vs_ui_notice(b, now, 1000);
    }
}

/* ---------------- FILES page ---------------- */
static const char name_chars[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-#";

static void files_refresh(void)
{
    for (unsigned i = 0; i < VS_SLOTS; ++i) {
        ui.slot_used[i] = 0; ui.slot_name[i][0] = 0;
        if (ui.hooks.slot_info) ui.slot_used[i] = (uint8_t)(ui.hooks.slot_info(i, ui.slot_name[i]) == 1);
    }
    ui.slots_known = 1;
}

static void name_char(int d)
{
    struct vs_state *s = vs_state();
    int n = (int)sizeof name_chars - 1, k = 0;
    while (k < n && name_chars[k] != s->name[ui.name_pos]) ++k;
    if (k >= n) k = 0;
    k = (k + d + n) % n;
    s->name[ui.name_pos] = name_chars[k];
}

static void slot_label(char *b, int slot, int bmax)
{
    char n[4]; sint(n, slot + 1, 2);
    scopy(b, "SLOT ", bmax); scat(b, n, bmax);
}

/* Double-press confirm: returns 1 when this press completes an armed action. */
static int confirmed(int key, uint32_t now, const char *ask)
{
    if (ui.confirm_key == key && (int32_t)(ui.confirm_until - now) > 0) { ui.confirm_key = -1; return 1; }
    ui.confirm_key = key; ui.confirm_until = now + 2500u;
    vs_ui_notice(ask, now, 2500);
    return 0;
}

/* After NEW or DEMO: nothing on the panel points into the old project. */
static void fresh_project(uint32_t now)
{
    ui.step_page = 0; ui.track = 0; ui.hold_key = -1;
    ui.cr_key = -1; ui.cr_orig_ok = 0; ui.clr_until = now;
    ui.song_cur = ui.song_top = 0; ui.song_from = 0; vs_song_from(0);
    vs_pattern_select(0);
}

/* 0 LOAD, 1 SAVE, 2 CLEAR, 3 NEW (empty), 4 DEMO */
static void file_action(int act, uint32_t now)
{
    struct vs_state *s = vs_state();
    int slot = ui.file_cur;
    char b[32];
    possess(0, now);
    if (act == 0) {
        if (!ui.slot_used[slot]) { vs_ui_notice("EMPTY SLOT", now, 1000); return; }
        int r = ui.hooks.slot_load ? ui.hooks.slot_load((unsigned)slot) : -1;
        if (r == 0) { scopy(b, "LOADED ", sizeof b); scat(b, ui.slot_name[slot], sizeof b); ui.loaded_at = now; }
        else scopy(b, "LOAD FAILED", sizeof b);
        vs_ui_notice(b, now, 1400);
    } else if (act == 1) {
        if (ui.slot_used[slot] && s->slot != slot && !confirmed(1, now, "SLOT USED: SAVE AGAIN")) return;
        int r = ui.hooks.slot_save ? ui.hooks.slot_save((unsigned)slot) : -1;
        if (r == 0) { slot_label(b, slot, sizeof b); scat(b, " SAVED", sizeof b); ui.saved_at = now; }
        else scopy(b, "SAVE FAILED", sizeof b);
        vs_ui_notice(b, now, 1400);
        files_refresh();
    } else if (act == 2) {
        if (!ui.slot_used[slot]) { vs_ui_notice("ALREADY EMPTY", now, 1000); return; }
        if (!confirmed(2, now, "CLEAR SLOT: PRESS AGAIN")) return;
        int r = ui.hooks.slot_erase ? ui.hooks.slot_erase((unsigned)slot) : -1;
        if (r == 0 && s->slot == slot) s->slot = 0xff;
        slot_label(b, slot, sizeof b); scat(b, r == 0 ? " CLEARED" : " CLEAR FAILED", sizeof b);
        vs_ui_notice(b, now, 1400);
        files_refresh();
    } else if (act == 3 || act == 4) {
        if (!confirmed(act, now, act == 3 ? "NEW EMPTY PROJECT: AGAIN" : "LOAD THE DEMOS: AGAIN")) return;
        vs_transport(0);
        if (act == 3) vs_engine_load_blank(); else vs_engine_load_defaults();
        vs_engine_apply_all();
        fresh_project(now);
        ui.loaded_at = now;
        vs_ui_notice(act == 3 ? "NEW PROJECT: DEAD AIR" : "DEMO PROJECT LOADED", now, 1600);
    }
}

/* CORRUPT: keys 1-15 each mutate the track a little (the same key again
 * undoes that one); key 16 puts the track back as it was before the first. */
static const char *const cr_modes[7] = { "ALL", "DRIFT", "SLIP", "STUTTER", "ERASE", "SPAWN", "ACCENT" };
static const char *const cr_says[7] = {
    "A MIX OF EVERY KIND", "HITS SLIDE A STEP", "NOTES SLIP UP OR DOWN", "HITS TURN INTO ROLLS",
    "HITS DISAPPEAR", "NEW HITS APPEAR", "ACCENTS FLIP" };
static unsigned cr_rand(void) { uint32_t x = ui.cr_rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; ui.cr_rng = x; return x >> 8; }
static int cr_has_orig(void)
{
    return ui.cr_orig_ok && ui.cr_orig_track == ui.track && ui.cr_orig_pat == vs_state()->current;
}
static void corrupt(int key, uint32_t now)
{
    uint8_t *s = pat()->steps[ui.track];
    int len = track_len(ui.track);
    char b[32], n[4];
    ui.cr_at = now;
    if (key == 15) {                                           /* 16: as it was */
        if (!cr_has_orig()) { vs_ui_notice("NOTHING TO RESTORE", now, 900); return; }
        for (int i = 0; i < VS_MAX_STEPS; ++i) s[i] = ui.cr_orig[i];
        ui.cr_key = -1; ui.cr_orig_ok = 0;
        vs_ui_notice("RESTORED: AS IT WAS", now, 1100);
        return;
    }
    scopy(b, "KEY ", sizeof b); sint(n, key + 1, 1); scat(b, n, sizeof b);
    if (ui.cr_key == key && ui.cr_track == ui.track) {         /* again: undo that one */
        for (int i = 0; i < VS_MAX_STEPS; ++i) s[i] = ui.cr_undo[i];
        ui.cr_key = -1;
        scat(b, " UNDONE", sizeof b); vs_ui_notice(b, now, 1000);
        return;
    }
    if (!cr_has_orig()) {                                      /* the first: remember the track */
        for (int i = 0; i < VS_MAX_STEPS; ++i) ui.cr_orig[i] = s[i];
        ui.cr_orig_track = (uint8_t)ui.track; ui.cr_orig_pat = vs_state()->current; ui.cr_orig_ok = 1;
    }
    for (int i = 0; i < VS_MAX_STEPS; ++i) ui.cr_undo[i] = s[i];
    ui.cr_key = (int8_t)key; ui.cr_track = (uint8_t)ui.track;
    ui.cr_rng = 0x9e3779b9u * (uint32_t)(key + 1) ^ (now | 1u);
    for (int c = 0; c < ui.cr_amount; ++c) {
        int i = (int)(cr_rand() % (unsigned)len), m = ui.cr_mode ? ui.cr_mode : 1 + (int)(cr_rand() % 6u);
        for (int k = 0; k < len && !(s[i] & VS_STEP_ON) == (m != 5); ++k) i = (i + 1) % len;   /* a hit (SPAWN: a gap) */
        uint8_t v = s[i];
        if (m == 1) {                                          /* DRIFT: a hit moves a step */
            int j = (i + (cr_rand() & 1u ? 1 : len - 1)) % len;
            if ((v & VS_STEP_ON) && !(s[j] & VS_STEP_ON)) { s[j] = v; s[i] = 0; }
        } else if (m == 2 && (v & VS_STEP_ON)) {               /* SLIP: its note moves */
            int nt = (v >> 4) + (cr_rand() & 1u ? 1 : -1) * (1 + (int)(cr_rand() & 1u));
            nt = nt < 0 ? 0 : (nt > 15 ? 15 : nt);
            s[i] = (uint8_t)((v & 0x0fu) | (unsigned)nt << 4);
        } else if (m == 3 && (v & VS_STEP_ON)) {               /* STUTTER: 1-3 extra hits */
            s[i] = (uint8_t)((v & ~VS_STEP_RATCHET) | (cr_rand() % 3u) << 2);
        } else if (m == 4 && (v & VS_STEP_ON)) s[i] = 0;       /* ERASE */
        else if (m == 5 && !(v & VS_STEP_ON)) {                /* SPAWN: a hit, its neighbour's note */
            s[i] = (uint8_t)(VS_STEP_ON | (s[(i + len - 1) % len] & VS_STEP_NOTE));
        } else if (m == 6 && (v & VS_STEP_ON)) s[i] = v ^ VS_STEP_ACCENT;
    }
    int changed = 0;
    for (int i = 0; i < len; ++i) changed += s[i] != ui.cr_undo[i];
    ui.cr_changed = (uint8_t)changed;
    if (!changed) { scat(b, ": NOTHING TO ROT", sizeof b); vs_ui_notice(b, now, 1000); ui.cr_key = -1; return; }
    scat(b, ": ", sizeof b); sint(n, changed, 1); scat(b, n, sizeof b);
    scat(b, changed == 1 ? " STEP ROTTED" : " STEPS ROTTED", sizeof b); vs_ui_notice(b, now, 1100);
}

/* EDIT + OCT-: clear the track's steps and locks; the same again within a
 * few seconds brings them back. */
static void clear_track(uint32_t now)
{
    struct vs_state *st = vs_state();
    uint8_t *s = pat()->steps[ui.track];
    struct vs_lock *l = st->lock[st->current];
    char b[32];
    scopy(b, vs_track_name((unsigned)ui.track), sizeof b);
    if ((int32_t)(ui.clr_until - now) > 0 && ui.clr_track == ui.track && ui.clr_pat == st->current) {
        for (int i = 0; i < VS_MAX_STEPS; ++i) s[i] = ui.clr_steps[i];
        for (int i = 0; i < VS_LOCKS; ++i)
            if (ui.clr_lock[i].step != 0xff && l[i].step == 0xff) l[i] = ui.clr_lock[i];
        ui.clr_until = now;
        vs_lock_clear(st->current, 0xfe, (unsigned)ui.track);      /* no step 0xfe: just refresh */
        scat(b, " IS BACK", sizeof b); vs_ui_notice(b, now, 1200);
        return;
    }
    int any = 0;
    for (int i = 0; i < VS_MAX_STEPS; ++i) { ui.clr_steps[i] = s[i]; any |= s[i]; s[i] = 0; }
    for (int i = 0; i < VS_LOCKS; ++i) {
        ui.clr_lock[i] = l[i];
        if (l[i].track != ui.track) ui.clr_lock[i].step = 0xff;
        else if (l[i].step != 0xff) any = 1;
    }
    vs_lock_clear(st->current, 0xff, (unsigned)ui.track);
    ui.cr_key = -1;
    if (!any) { scat(b, " IS ALREADY EMPTY", sizeof b); vs_ui_notice(b, now, 1000); return; }
    ui.clr_track = (uint8_t)ui.track; ui.clr_pat = st->current; ui.clr_until = now + 4000u;
    scat(b, " CLEARED: AGAIN = UNDO", sizeof b); vs_ui_notice(b, now, 4000);
}

/* Knobs speed up the faster they turn: a slow detent moves one step, a quick
 * spin up to eight per detent. A change of direction starts slow again. */
static int accel(int k, int d, uint32_t now)
{
    if (!d) return 0;
    uint32_t dt = now - ui.enc_at[k];
    int same = (d > 0 ? 1 : -1) == ui.enc_dir[k];
    ui.enc_at[k] = now; ui.enc_dir[k] = (int8_t)(d > 0 ? 1 : -1);
    if (!same || dt >= 160u) return d;
    int m = 1 + (int)(160u - dt) / 20;
    return d * (m > 8 ? 8 : m);
}

/* the next (d = 1) or previous category; no row is lit until a knob turns */
static void cat_step(int *page, int pages, int d)
{
    *page = (*page + d + pages) % pages; ui.knob_focus = 4;
}
/* the parameter a sound-page entry edits (BASS is a synth in this build) */
#define SOUND_P(k) ((int)vs_sound_param((unsigned)ui.track, (unsigned)(ui.sound_page * 4 + (k))))
#define PARAM_NAME(t, p) vs_param_label((unsigned)(t), (unsigned)(p))

void vs_ui_update(const struct vs_input *in, uint32_t now)
{
    struct vs_state *st = vs_state();
    if (ui.boot_start == 0xffffffffu) ui.boot_start = now;
    uint32_t held = in->buttons, press = in->buttons & ~ui.prev_buttons;
    uint32_t kpress = in->keys & ~ui.prev_keys;
    uint32_t release = ui.prev_buttons & ~in->buttons;
    ui.prev_buttons = in->buttons; ui.prev_keys = in->keys;

    if (ui.view == VIEW_BOOT) {
        if (now - ui.boot_start > 4200u || press || kpress) ui.view = VIEW_SEQ;
        if (!press && !kpress) return;
    }

    /* --- buttons --- */
    if (press & (1u << VS_B_PLAY)) vs_transport(!vs_running());
    if (press & (1u << VS_B_REC)) {
        ui.live = !ui.live;
        vs_ui_notice(ui.live ? "LIVE: BLACK KEYS PLAY" : "LIVE OFF", now, 1100);
    }
    if (press & (1u << VS_B_SEQ)) ui.view = VIEW_SEQ;
    /* The sound and FX pages go a category at a time: ENV (or
     * FX) again or OCT+ = the next category, OCT- = the one before. */
    if (press & (1u << VS_B_ENV)) {
        if (ui.view == VIEW_SOUND) cat_step(&ui.sound_page, N_SOUND, 1);
        ui.view = VIEW_SOUND;
    }
    if (press & (1u << VS_B_FX)) {
        if (ui.view == VIEW_FX) cat_step(&ui.fx_page, N_FX, 1);
        ui.view = VIEW_FX;
    }
    if ((ui.view == VIEW_SOUND || ui.view == VIEW_FX || ui.view == VIEW_LFO) && !(held & (1u << VS_B_EDIT))) {
        int *pg = ui.view == VIEW_SOUND ? &ui.sound_page : ui.view == VIEW_FX ? &ui.fx_page : &ui.lfo_page;
        int np = ui.view == VIEW_SOUND ? N_SOUND : ui.view == VIEW_FX ? N_FX : VS_LFOS;
        if (press & (1u << VS_B_OCT_UP)) cat_step(pg, np, 1);
        if (press & (1u << VS_B_OCT_DOWN)) cat_step(pg, np, -1);
        press &= ~((1u << VS_B_OCT_UP) | (1u << VS_B_OCT_DOWN));
    }
    /* A tap of EDIT on its own: the KEYS page (again: the grid). There the
     * white keys play the selected track in the key and scale, and record its
     * notes while REC and PLAY are on. Held with another control, EDIT does
     * what it always did. */
    if (press & (1u << VS_B_EDIT)) { ui.edit_at = now; ui.edit_used = 0; ui.edit_down_at = now; }
    if ((held & (1u << VS_B_EDIT)) && ((press & ~(1u << VS_B_EDIT)) || kpress)) ui.edit_used = 1;
    if ((release & (1u << VS_B_EDIT)) && !ui.edit_used && now - ui.edit_at < 500u) {
        /* off -> the KEYS page, keyboard on -> the grid, keyboard still on -> off */
        if (ui.view == VIEW_KEY) { ui.view = VIEW_SEQ; vs_ui_notice("KEYBOARD STAYS ON: EDIT = OFF", now, 1600); }
        else if (ui.keys) { ui.keys = 0; vs_ui_notice("KEYBOARD OFF: KEYS = STEPS", now, 1200); }
        else { ui.view = VIEW_KEY; ui.keys = 1; }
    }
    if (ui.view == VIEW_KEY && !(held & (1u << VS_B_EDIT))) {    /* OCT+/OCT-: the track an octave up/down */
        if (press & (1u << VS_B_OCT_UP)) vs_octave((unsigned)ui.track, 1);
        if (press & (1u << VS_B_OCT_DOWN)) vs_octave((unsigned)ui.track, -1);
        press &= ~((1u << VS_B_OCT_UP) | (1u << VS_B_OCT_DOWN));
    }
    if (ui.view == VIEW_KEY) ui.keys = 1;
    /* EDIT + SEQ: clear the whole pattern, every track (press twice) */
    if ((press & (1u << VS_B_SEQ)) && (held & (1u << VS_B_EDIT)) && confirmed(10, now, "CLEAR PATTERN: AGAIN")) {
        for (int t = 0; t < VS_TRACKS; ++t) {
            for (int i = 0; i < VS_MAX_STEPS; ++i) pat()->steps[t][i] = 0;
            vs_lock_clear(st->current, 0xff, (unsigned)t);
        }
        vs_ui_notice("PATTERN CLEARED", now, 1200);
    }
    if (press & (1u << VS_B_GLO)) ui.view = ui.view == VIEW_GLO ? VIEW_SONG : VIEW_GLO;   /* GLO again: SONG */
    /* SCL / ARP: a quick tap on its own opens BASS / MIXER (tap again: grid) */
    if (press & (1u << VS_B_SCL)) { ui.scl_at = now; ui.scl_used = 0; }
    if (press & (1u << VS_B_ARP)) { ui.arp_at = now; ui.arp_used = 0; }
    if ((release & (1u << VS_B_SCL)) && !ui.scl_used && now - ui.scl_at < 500u) {
        ui.view = ui.view == VIEW_BASS ? VIEW_SEQ : VIEW_BASS;
        if (ui.view == VIEW_BASS) { ui.cr_orig_ok = 0; ui.cr_key = -1; ui.knob_focus = 4; }   /* a fresh start */
    }
    if ((release & (1u << VS_B_ARP)) && !ui.arp_used && now - ui.arp_at < 500u)
        ui.view = ui.view == VIEW_MIX ? VIEW_SEQ : VIEW_MIX;
    if (press & (1u << VS_B_HOME)) {                         /* HOME: the Usher's room, again: the grid */
        if (ui.view == VIEW_USHER) ui.view = VIEW_SEQ;
        else ui.view = VIEW_USHER;
    }
    if (press & (1u << VS_B_OCT_DOWN)) {
        if (held & (1u << VS_B_EDIT)) clear_track(now);
        else if (ui.step_page > 0) --ui.step_page, ui.follow_hold = now + 3000u;
    }
    if (press & (1u << VS_B_OCT_UP)) {
        if (held & (1u << VS_B_EDIT)) {
            int next = (st->current + 1) % VS_PATTERNS;
            st->pattern[next] = st->pattern[st->current];
            for (int i = 0; i < VS_LOCKS; ++i) st->lock[next][i] = st->lock[st->current][i];
            char b[24]; scopy(b, "COPIED TO ", sizeof b); char n[4]; sint(n, next + 1, 2); scat(b, n, sizeof b);
            vs_ui_notice(b, now, 1100);
        } else if (ui.step_page < 3) ++ui.step_page, ui.follow_hold = now + 3000u;
    }
    /* LFO alone: after a moment, Possession for as long as it is held */
    if (press & (1u << VS_B_LFO)) { ui.lfo_at = now; ui.lfo_used = 0; }
    if (held & (1u << VS_B_LFO)) {
        if (!ui.lfo_used && !ui.possessed && now - ui.lfo_at >= 220u) possess(1, now);
    } else {
        if ((release & (1u << VS_B_LFO)) && !ui.lfo_used && !ui.possessed) {   /* a tap: LFOs (again: the other LFO) */
            if (ui.view == VIEW_LFO) cat_step(&ui.lfo_page, VS_LFOS, 1);
            else ui.view = VIEW_LFO;
        }
        possess(0, now);
    }
    if (ui.hold_key >= 0 && !(in->keys >> white_keys[ui.hold_key] & 1u)) {
        if (ui.hold_was_on && !ui.hold_edit) pat()->steps[ui.hold_track][ui.hold_step] &= VS_STEP_NOTE;
        ui.hold_key = -1;
    }
    if (press & (1u << VS_B_SAVE)) {
        possess(0, now);
        if (ui.view == VIEW_FILE) file_action(1, now);            /* SAVE again = save slot */
        else {
            ui.view = VIEW_FILE;
            ui.file_cur = vs_state()->slot < VS_SLOTS ? vs_state()->slot : ui.file_cur;
            files_refresh();
        }
    }

    /* --- black keys: tracks and performance macros --- */
    for (int b = 0; b < 8; ++b) {
        if (!(kpress >> black_keys[b] & 1u)) continue;
        if (held & (1u << VS_B_EDIT)) {
            st->mute ^= (uint8_t)(1u << b);
            continue;
        }
        if (held & (1u << VS_B_ARP)) {                 /* ARP + black key: solo it (again: unsolo) */
            unsigned m = vs_solo_mask() ^ (1u << b);
            vs_solo(m); ui.arp_used = 1; ui.track = b;
            char nb[24]; scopy(nb, vs_track_name((unsigned)b), sizeof nb);
            scat(nb, m >> b & 1u ? " SOLO" : (m ? " UNSOLOED" : "SOLO OFF: ALL PLAY"), sizeof nb);
            if (!m) scopy(nb, "SOLO OFF: ALL PLAY", sizeof nb);
            vs_ui_notice(nb, now, 1100);
            continue;
        }
        ui.track = b;
        if (ui.keys) { if (!vs_running()) vs_trigger_note((unsigned)b, 100, 0); continue; }   /* KEYS: pick who plays */
        if (ui.live) {
            int acc = (held & (1u << VS_B_LFO)) != 0;
            if (acc) ui.lfo_used = 1;
            vs_trigger((unsigned)b, acc ? 127 : 100);
            if (vs_running()) vs_record_hit((unsigned)b, (unsigned)acc);
        } else if (ui.view == VIEW_SOUND || ui.view == VIEW_LFO || ui.view == VIEW_BASS || ui.view == VIEW_MIX) {
            vs_trigger((unsigned)b, 100);             /* audition: hear the shaping, stopped or not */
        }
    }
    {   /* KEYS: a white key held keeps the synth's note open */
        unsigned down = 0;
        for (int i = 0; i < 16; ++i) down |= in->keys >> white_keys[i] & 1u;
        vs_hold(ui.keys && down ? 1u << ui.track : 0u);
    }
    unsigned perf = 0;
    if (in->keys >> black_keys[8] & 1u) perf |= VS_PERF_FILL;
    if (in->keys >> black_keys[9] & 1u) perf |= VS_PERF_STUTTER;
    if (in->keys >> black_keys[10] & 1u) perf |= VS_PERF_BLAST;
    vs_perf(perf | (ui.possessed ? VS_PERF_POSSESS | VS_PERF_GLITCH : 0u));   /* the window crawls on */
    if (perf == 7u && ui.perf != 7u) ui.seam_until = now + 2500u;   /* easter egg */
    ui.perf = perf;

    /* --- white keys: steps (on the FILES page, keys 1-4 are actions) --- */
    for (int i = 0; i < 16; ++i) {
        if (!(kpress >> white_keys[i] & 1u)) continue;
        if (ui.view == VIEW_FILE) { if (i < 5) file_action(i, now); }
        else if (ui.view == VIEW_SONG && !held) { if (i < 4) song_action(i, now); }
        else if (ui.view == VIEW_USHER && !(held & (1u << VS_B_HOME))) continue;   /* the room is for watching */
        else if (ui.view == VIEW_BASS && !held) corrupt(i, now);      /* CORRUPT */
        else if (ui.keys && !(held & ~(1u << VS_B_LFO))) {   /* KEYS: key i = scale note i */
            int acc = (in->buttons & (1u << VS_B_LFO)) != 0;
            if (acc) ui.lfo_used = 1;
            vs_trigger_note((unsigned)ui.track, acc ? 127 : 100, (unsigned)i);
            if (ui.live && vs_running()) vs_record_note((unsigned)ui.track, (unsigned)acc, (unsigned)i);
            char b[12], nm[6]; vs_note_name((unsigned)ui.track, (unsigned)i, nm);
            scopy(b, ui.live && vs_running() ? "REC " : "", sizeof b); scat(b, nm, sizeof b);
            vs_ui_notice(b, now, 500);
        }
        else step_press(i, held, now);
    }

    /* --- encoders --- */
    if (ui.view == VIEW_FILE) {
        /* SELECT or K1 moves through slots; K3/K4 edit the project name */
        int d = in->enc[0] + in->enc[2];
        if (d) { ui.file_cur = (ui.file_cur + (d > 0 ? 1 : -1) + VS_SLOTS) % VS_SLOTS; ui.confirm_key = -1; }
        if (in->enc[4]) { ui.name_pos += in->enc[4] > 0 ? 1 : -1; if (ui.name_pos < 0) ui.name_pos = 0; if (ui.name_pos >= VS_NAME_LEN) ui.name_pos = VS_NAME_LEN - 1; }
        if (in->enc[5]) name_char(in->enc[5] > 0 ? 1 : -1);
        ui.prev_buttons = in->buttons;
        return;
    }
    /* The mixer and bass pages: K1 picks the track, K2 sets it.
     * Map that onto the four-knob logic below, as if that track's knob turned.
     * (Sound, FX and GLOBAL show one category of four: K1-K4 turn them.) */
    struct vs_input mapped = *in;
    for (int k = 1; k < 6; ++k) mapped.enc[k] = (int16_t)accel(k, in->enc[k], now);
    if (ui.view == VIEW_KEY) {                    /* K1 key, K2 scale, K3 octave, K4 track */
        if (in->enc[2]) vs_key_step(in->enc[2]);
        if (in->enc[3]) vs_scale_step(in->enc[3]);
        if (in->enc[4]) vs_octave((unsigned)ui.track, in->enc[4]);
        if (in->enc[5]) ui.track = (ui.track + (in->enc[5] > 0 ? 1 : -1) + VS_TRACKS) % VS_TRACKS;
        for (int k = 2; k < 6; ++k) mapped.enc[k] = 0;
        for (int k = 0; k < 4; ++k) if (in->enc[2 + k]) ui.knob_focus = (uint8_t)k;
    } else
    if (ui.view == VIEW_BASS) {                   /* CORRUPT: K1 track, K2 amount, K3 mode */
        if (in->enc[2]) { ui.track = (ui.track + (in->enc[2] > 0 ? 1 : -1) + VS_TRACKS) % VS_TRACKS; ui.cr_key = -1; }
        if (in->enc[3]) { int a = ui.cr_amount + (in->enc[3] > 0 ? 1 : -1); ui.cr_amount = (uint8_t)(a < 1 ? 1 : (a > 16 ? 16 : a)); }
        if (in->enc[4]) ui.cr_mode = (uint8_t)((ui.cr_mode + (in->enc[4] > 0 ? 1 : 6)) % 7);
        for (int k = 2; k < 6; ++k) mapped.enc[k] = 0;
        for (int k = 0; k < 3; ++k) if (in->enc[2 + k]) ui.knob_focus = (uint8_t)k;
    } else
    if (ui.view == VIEW_MIX) {
        int pick = in->enc[2], d = mapped.enc[3];
        for (int k = 2; k < 6; ++k) mapped.enc[k] = 0;
        if (pick) ui.track = (ui.track + (pick > 0 ? 1 : -1) + VS_TRACKS) % VS_TRACKS;
        if (d) mapped.enc[2 + (ui.track & 3)] = (int16_t)d;
    }
    for (int k = 2; k < 6; ++k) if (mapped.enc[k]) ui.knob_at = now;
    in = &mapped;
    for (int k = 0; k < 4; ++k) if (in->enc[2 + k]) ui.knob_focus = (uint8_t)k;
    if (in->enc[0]) {
        ui.track = (ui.track + (in->enc[0] > 0 ? 1 : -1) + VS_TRACKS) % VS_TRACKS;
    }
    if (in->enc[1]) vs_mparam_set(VS_M_TEMPO, st->mparam[VS_M_TEMPO] + in->enc[1]);
    if (in->enc[6]) {
        int d = in->enc[6] > 0 ? 1 : -1;
        if (ui.view == VIEW_SOUND) ui.sound_page = (ui.sound_page + d + N_SOUND) % N_SOUND, ui.pick = 0;
        else if (ui.view == VIEW_FX) ui.fx_page = (ui.fx_page + d + N_FX) % N_FX, ui.pick = 0;
        else if (ui.view == VIEW_LFO) ui.lfo_page = (ui.lfo_page + d + VS_LFOS) % VS_LFOS;
        else {
            ui.step_page += d; if (ui.step_page < 0) ui.step_page = 0; if (ui.step_page > 3) ui.step_page = 3;
            ui.follow_hold = now + 3000u;                  /* paged by hand: LIVE stops following for a moment */
        }
    }
    if (ui.hold_key >= 0) {        /* a held step: knobs lock that step's sound, or set its note */
        for (int k = 0; k < 4; ++k) {
            int d = in->enc[2 + k];
            if (!d) continue;
            int p = -1;                                       /* -1: the note */
            if (ui.view == VIEW_SOUND) p = SOUND_P(k);
            else if (ui.view == VIEW_SEQ && k < 3) { static const uint8_t ql[3] = { VS_DRIVE, VS_DTYPE, VS_DECAY }; p = ql[k]; }
            uint8_t *sp = &pat()->steps[ui.hold_track][ui.hold_step];
            *sp |= VS_STEP_ON;
            ui.hold_edit = 1;
            char b[24], nm[8];
            if (p < 0) {
                int n = (*sp >> 4) + (d > 0 ? 1 : -1);
                if (n < 0) n = 0;
                if (n > 15) n = 15;
                *sp = (uint8_t)((*sp & 0x0fu) | (unsigned)n << 4);
                vs_note_name((unsigned)ui.hold_track, (unsigned)n, nm);
                scopy(b, "NOTE ", sizeof b); scat(b, nm, sizeof b);
                if (!vs_running()) vs_trigger_note((unsigned)ui.hold_track, 100, (unsigned)n);
            } else {
                int v = vs_lock_get(st->current, (unsigned)ui.hold_step, (unsigned)ui.hold_track, (unsigned)p);
                if (v < 0) v = st->param[ui.hold_track][p];
                int stp = param_step(p);
                v = stp > 1 ? snap(v, stp) + (d > 0 ? stp : -stp) : v + d;
                v = v < 0 ? 0 : (v > 127 ? 127 : v);
                if (vs_lock_set(st->current, (unsigned)ui.hold_step, (unsigned)ui.hold_track, (unsigned)p, v) < 0) {
                    vs_ui_notice("LOCKS FULL (16)", now, 1200);
                    continue;
                }
                vs_value_format((unsigned)ui.hold_track, (unsigned)p, v, nm);
                scopy(b, "LOCK ", sizeof b); scat(b, PARAM_NAME(ui.hold_track, p), sizeof b);
                scat(b, " ", sizeof b); scat(b, nm, sizeof b);
            }
            vs_ui_notice(b, now, 900);
        }
    } else
    for (int k = 0; k < 4; ++k) {
        int d = in->enc[2 + k];
        if (!d) continue;
        if (ui.view == VIEW_LFO) {                             /* K1 target, K2 shape, K3 rate, K4 depth */
            int v = vs_lfo_get((unsigned)ui.track, (unsigned)ui.lfo_page, (unsigned)k);
            int dd = (k == VS_LFO_SHAPE || k == VS_LFO_RATE) ? (d > 0 ? 1 : -1) : d;
            if (k == VS_LFO_DEST && dd > 4) dd = 4;
            if (k == VS_LFO_DEST && dd < -4) dd = -4;
            vs_lfo_set((unsigned)ui.track, (unsigned)ui.lfo_page, (unsigned)k, v + dd);
        } else
        if (ui.view == VIEW_SOUND) {
            int p = SOUND_P(k), step = param_step(p);
            int v = st->param[ui.track][p];
            v = step > 1 ? snap(v, step) + (d > 0 ? step : -step) : v + d;
            vs_param_set((unsigned)ui.track, (unsigned)p, v);
            /* turning a send up on a track that is not routed to the FX routes it */
            if (p >= VS_CHO && p <= VS_VRB && d > 0 && !(st->fx_on >> ui.track & 1u)) {
                vs_fx_route((unsigned)ui.track, 1);
                vs_ui_notice("FX ON", now, 900);
            }
        } else if (ui.view == VIEW_SONG) {
            struct vs_song_step *e = &st->song[ui.song_cur];
            int dd = d > 0 ? 1 : -1;
            if (k == 0) {                                      /* K1: which entry */
                ui.song_cur += dd;
                if (ui.song_cur < 0) ui.song_cur = 0;
                if (ui.song_cur >= st->song_len) ui.song_cur = st->song_len ? st->song_len - 1 : 0;
            } else if (k == 1 && st->song_len) {               /* K2: its pattern */
                e->pattern = (uint8_t)((e->pattern + dd + VS_PATTERNS) % VS_PATTERNS);
            } else if (k == 2 && st->song_len) {               /* K3: its bars */
                int b = e->bars + dd; e->bars = (uint8_t)(b < 1 ? 1 : (b > 64 ? 64 : b));
            } else if (k == 3) {                               /* K4: loop or stop at the end */
                st->song_stop = d > 0;
                vs_ui_notice(st->song_stop ? "SONG ENDS: STOP" : "SONG ENDS: LOOP", now, 900);
            }
        } else if (ui.view == VIEW_FX) {
            int p = ui.fx_page * 4 + k, step = mparam_step(p);
            int v = st->mparam[p];
            v = step > 1 ? snap(v, step) + (d > 0 ? step : -step) : v + d;
            vs_mparam_set((unsigned)p, v);
        } else if (ui.view == VIEW_GLO) {
            glo_edit(k, d, now);
        } else if (ui.view == VIEW_BASS || ui.view == VIEW_MIX) {   /* K1-K4: the selected track's bank of four */
            int t = (ui.track & ~3) + k;
            if (ui.view == VIEW_BASS) vs_bass_set((unsigned)t, st->bass[t] + d);
            else vs_param_set((unsigned)t, VS_LEVEL, st->param[t][VS_LEVEL] + d);
        } else {                                   /* SEQ: quick sound shaping */
            static const uint8_t quick[4] = { VS_DRIVE, VS_DTYPE, VS_DECAY, VS_TUNE };
            int p = quick[k], step = param_step(p);
            int v = st->param[ui.track][p];
            v = step > 1 ? snap(v, step) + (d > 0 ? step : -step) : v + d;
            vs_param_set((unsigned)ui.track, (unsigned)p, v);
        }
    }

    /* LIVE: while it plays, the grid turns its page with the playhead, so a
     * take can run through all 64 steps (paging by hand pauses it for 3 s) */
    if (ui.live && vs_running() && (ui.view == VIEW_SEQ || ui.view == VIEW_KEY) && (int32_t)(now - ui.follow_hold) >= 0) {
        int pg = (int)vs_track_position((unsigned)ui.track) / 16;
        ui.step_page = pg > 3 ? 3 : pg;
    }
    vs_lfo_run(now);
    vs_locks_prepare();

    /* The MASTER knob is hardware volume (SDK output level, set by the
     * platform each loop); OUT on the FX OUTPUT page trims the engine. */
    (void)in->knob;
}

/* ------------------------------------------------------------------ */
/* Drawing                                                             */
/* ------------------------------------------------------------------ */

/* What the Magic Maker says now (both looks show it). */
static const char *usher_say(uint32_t now, int *speaking)
{
    struct vs_state *s = vs_state();
    *speaking = 1;
    if ((int32_t)(ui.seam_until - now) > 0) return "YOU FOUND THE SEAM.";
    if (ui.possessed) return "SOMETHING ELSE\nIS PLAYING NOW.";
    if (ui.view == VIEW_BASS) return ui.cr_key >= 0 ? "IT IS SPREADING.\nTOUCH IT AGAIN TO MAKE IT FORGET." : "GIVE IT A KEY.\nIT WILL ROT FROM THERE.";
    if (ui.perf & VS_PERF_BLAST) return "YES.\nLOUDER.";
    if (ui.perf & VS_PERF_STUTTER) return "AGAIN. AGAIN.\nAGAIN. AGAIN.";
    if (ui.perf & VS_PERF_FILL) return "EVERYTHING\nAT ONCE.";
    if (ui.saved_at && now - ui.saved_at < 4000u) return "IT WILL REMEMBER.";
    if (ui.loaded_at && now - ui.loaded_at < 4000u) return "IT REMEMBERS YOU.";
    if (s->current == 12) return "NOT THIS ONE.";
    if (s->mparam[VS_M_TEMPO] == 66) return "THE ROOM\nHAS CHANGED.";
    if (!vs_running()) {
        if (now - ui.stopped_at > 120000u) { *speaking = 0; return "Z Z Z"; }
        if (!ui.ever_played) return "WAKE THE MACHINE.\nPRESS PLAY.";
        return "PRESS PLAY.\nTHE ROOM IS WAITING.";
    }
    if (!ui.line || now - ui.line_at > 9000u) {
        ui.line_next = (ui.line_next + 1 + (int)(vs_gfx_rand() % 5u)) % N_LINES;
        ui.line = usher_lines[ui.line_next];
        ui.line_at = now;
    }
    return ui.line;
}

/* Boot fire: heat rises and cools; shared by both looks. */
static void fire_step(void)
{
    for (int y = 0; y < FIRE_H - 1; ++y)
        for (int x = 0; x < FIRE_W; ++x) {
            uint32_t r = vs_gfx_rand();
            int src = fire[(y + 1) * FIRE_W + x];
            int dx = x + (int)(r % 3u) - 1;   /* symmetric flicker */
            if (dx < 0) dx = 0;
            if (dx >= FIRE_W) dx = FIRE_W - 1;
            int v = src - (int)((r >> 4) & 1u) - ((r >> 5 & 7u) == 0);
            fire[y * FIRE_W + dx] = (uint8_t)(v < 0 ? 0 : v);
        }
}

/* All drawing: black and red, big type (vs_draw.h). */
#include "vs_draw.h"

void vs_ui_leds(uint8_t out[41])
{
    for (int i = 0; i < 41; ++i) out[i] = 0;
    out[VS_B_PLAY] = (uint8_t)vs_running();
    out[VS_B_REC] = (uint8_t)ui.live;
    out[VS_B_SEQ] = ui.view == VIEW_SEQ;
    out[VS_B_ENV] = ui.view == VIEW_SOUND;
    out[VS_B_FX] = ui.view == VIEW_FX;
    out[VS_B_GLO] = ui.view == VIEW_GLO || (ui.view == VIEW_SONG && (ui.frame & 4u));
    out[VS_B_SAVE] = ui.view == VIEW_FILE;
    out[VS_B_HOME] = ui.view == VIEW_USHER;
    out[VS_B_SCL] = ui.view == VIEW_BASS;
    out[VS_B_EDIT] = ui.keys;
    out[VS_B_ARP] = ui.view == VIEW_MIX;
    out[VS_B_LFO] = ui.possessed ? (ui.frame & 2u) != 0 : ui.view == VIEW_LFO;
    struct vs_pattern *p = pat();
    unsigned pos = vs_track_position((unsigned)ui.track);
    for (int i = 0; i < 16; ++i) {
        int s = ui.step_page * 16 + i;
        int on = s < track_len(ui.track) && (p->steps[ui.track][s] & VS_STEP_ON);
        if (vs_running() && (int)pos == s) on = !on;
        out[14 + white_keys[i]] = (uint8_t)on;
    }
    out[14 + black_keys[ui.track]] = 1;
}
