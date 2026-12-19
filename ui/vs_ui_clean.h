/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Velvet Static, readability look ("VELVET STATIC CLEAN").
 *
 * Included by vs_ui.c in place of the velvet-and-static drawing when the
 * build sets VS_UI_CLEAN. Only drawing lives here: the panel logic, pages
 * and controls are the same as the main firmware.
 *
 * Black and red only. Heavy type, one thing per row, dotted rules between
 * rows and an inverted bar for whatever is selected. Kept from the main
 * look: the boot title that burns away, the Magic Maker's weeping eyes and
 * his typewriter lines, the eye that opens while the pattern runs, track
 * names that flare on a hit, the slow rolling band, and Possession's shake. */

#define INK   C_B4      /* main type */
#define INK2  C_B3      /* secondary type */
#define DIM   C_V7      /* labels */
#define FAINT C_V4      /* empty things, unlit segments */
#define HOT   C_FLASH   /* the brightest highlight */
#define FILL  C_RED

#define TOP 27          /* first content row, under the header */
#define BOT 222         /* footer rule */

/* Lit segments run up this ramp from left to right. */
static const uint8_t ramp[10] = { C_V4, C_V5, C_V6, C_V7, C_V8, C_V9, C_V10, C_RED, C_B3, C_B4 };

static void dotted(int x, int y, int w, uint8_t c)
{
    for (int i = 0; i < w; i += 3) vs_gfx_pixel(x + i, y, c);
}

/* A framed tag, or a solid one when on. Returns its width. */
static int chip(int x, int y, const char *s, int on, int scale)
{
    int w = vs_gfx_text_width(s, scale) + 6, h = 8 * scale + 4;
    if (on) vs_gfx_rect(x, y, w, h, INK);
    else vs_gfx_frame(x, y, w, h, DIM);
    vs_gfx_text(x + 3, y + 2, s, on ? C_BLACK : INK2, scale);
    return w;
}

/* A horizontal meter in segments that brighten toward the right. */
static void meter(int x, int y, int w, int h, int v, int max, int on)
{
    int lit = max > 0 ? v * w / max : 0;
    for (int i = 0; i < w; i += 4) {
        int sw = i + 3 <= w ? 3 : w - i;
        uint8_t c = C_V2;
        if (i < lit) c = on ? ramp[i * 10 / w] : FAINT;
        vs_gfx_rect(x + i, y, sw, h, c);
    }
}

/* The transport eye: shut while stopped, open and blinking while running. */
static void eye_glyph(int ex, int ey, uint32_t now)
{
    if (vs_running()) {
        int blink = (now / 120) % 16 == 0;
        vs_gfx_hline(ex - 5, ey, 11, INK2);
        if (!blink) { vs_gfx_rect(ex - 3, ey - 3, 7, 7, INK); vs_gfx_rect(ex - 2, ey - 2, 5, 5, FILL); vs_gfx_rect(ex - 1, ey - 1, 3, 3, C_BLACK); }
    } else {
        vs_gfx_hline(ex - 5, ey, 11, C_V6);
    }
}

/* Header: the screen's title in heavy type, the tempo and the eye at the right.
 * Returns where the title ends, for a tag beside it. */
static int top(const char *title, uint32_t now)
{
    int ex = vs_gfx_text_bold(4, 4, title, INK, 2);
    char b[8]; sint(b, vs_state()->mparam[VS_M_TEMPO], 1);
    int w = vs_gfx_text_bold_width(b, 2);
    vs_gfx_text_bold(VS_W - 4 - w, 4, b, INK2, 2);
    eye_glyph(VS_W - 4 - w - 12, 11, now);
    dotted(0, 23, VS_W, C_V5);
    return ex;
}

static void bottom(uint32_t now, const char *hint)
{
    vs_gfx_rect(0, BOT, VS_W, VS_H - BOT, C_BLACK);
    int x0 = 0;
    if (ui.live) { vs_gfx_rect(0, BOT + 1, 34, VS_H - BOT - 1, FILL); vs_gfx_text_bold(4, BOT + 5, "LIVE", C_BLACK, 1); x0 = 36; }
    if ((int32_t)(ui.notice_until - now) > 0 && ui.notice[0]) {     /* notices: black on a bright bar */
        vs_gfx_rect(x0, BOT + 1, VS_W - x0, VS_H - BOT - 1, INK);
        vs_gfx_text_center((x0 + VS_W) / 2, BOT + 5, ui.notice, C_BLACK, 1);
    } else {
        dotted(0, BOT, VS_W, C_V5);
        vs_gfx_text_center((x0 + VS_W) / 2, BOT + 5, hint, INK2, 1);
    }
}

/* --- The Magic Maker: eyes that weep red light, and what he has to say --- */
static void mm_eyes(int cx, int ey, int ew, int eh, int gap, int tear_len, uint32_t now)
{
    int kick = (int)vs_track_activity(0);
    int asleep = !vs_running() && now - ui.stopped_at > 120000u;
    int lx = cx - gap / 2 - ew, rx = cx + gap / 2;
    if (vs_state()->current == 12) return;                       /* turned away */
    if (asleep || (now % 5200u) < 130u) {
        vs_gfx_hline(lx, ey + eh / 2, ew, C_V5); vs_gfx_hline(rx, ey + eh / 2, ew, C_V5);
        return;
    }
    if (kick > 150 && ew > 6) {                                   /* flare: grows with the kick */
        int g = 1 + kick / 80;
        vs_gfx_rect(lx - g, ey - g, ew + 2 * g, eh + 2 * g, C_V6);
        vs_gfx_rect(rx - g, ey - g, ew + 2 * g, eh + 2 * g, C_V6);
    }
    uint8_t eye = kick > 190 || ui.possessed ? HOT : (kick > 90 ? INK : C_V9);
    vs_gfx_rect(lx, ey, ew, eh, eye); vs_gfx_rect(rx, ey, ew, eh, eye);
    if (ew > 6) for (int e = 0; e < 2; ++e) {                     /* almond corners */
        int x = e ? rx : lx;
        vs_gfx_rect(x, ey, 2, 1, C_BLACK); vs_gfx_rect(x + ew - 2, ey, 2, 1, C_BLACK);
        vs_gfx_rect(x, ey + eh - 1, 2, 1, C_BLACK); vs_gfx_rect(x + ew - 2, ey + eh - 1, 2, 1, C_BLACK);
        vs_gfx_rect(x + ew / 2 - 2, ey + 2, 4, eh - 4, C_BLACK);   /* pupil */
    }
    int s = ew > 6 ? 2 : 1;                                       /* tear width */
    int bright = (int)vs_output_peak() > 140;
    for (int e = 0; e < 2; ++e) {
        int x = (e ? rx : lx) + ew / 2 - s / 2 - (e ? 0 : 1);
        for (int k = 0; k < tear_len; ++k) {
            int wob = s > 1 ? vs_gfx_isin((int)(now / 20u) + k * 9 + e * 80) / 90 : 0;
            vs_gfx_rect(x + wob, ey + eh + k, s, 1, k < 2 ? C_V9 : C_V6);
        }
        int pos = (int)((now / 45u + (unsigned)(e * 5)) % (unsigned)(tear_len > 2 ? tear_len - 2 : 1));
        int wob = s > 1 ? vs_gfx_isin((int)(now / 20u) + pos * 9 + e * 80) / 90 : 0;
        vs_gfx_rect(x + wob, ey + eh + pos, s, 3, bright ? HOT : INK2);
    }
}

/* His words, typed out a letter at a time; lines are centered when cx > 0. */
static void mm_words(int x, int cx, int y, int lh, int max_lines, uint8_t c, uint32_t now)
{
    int speaking;
    const char *say = usher_say(now, &speaking);
    static const char *shown; static uint32_t shown_at;
    if (say != shown) { shown = say; shown_at = now; }
    int reveal = (int)((now - shown_at) / 40u), n = 0, ln = 0, li = 0;
    char line[26];
    for (const char *p = say;; ++p) {
        int stop = n >= reveal;
        if (*p == '\n' || *p == 0 || li == 24 || stop) {
            line[li] = 0;
            int lx = cx > 0 ? cx - vs_gfx_text_width(line, 1) / 2 : x;
            if (ln < max_lines) {
                int ex = vs_gfx_text(lx, y + ln * lh, line, c, 1);
                if (stop && ((now / 120u) & 1u)) vs_gfx_rect(ex, y + ln * lh + 7, 5, 1, c);
            }
            if (!*p || stop) break;
            ++ln; li = 0;
            if (*p == '\n') { ++n; continue; }
        }
        line[li++] = *p; ++n;
    }
}

/* --- SEQ --- */
static void draw_seq(uint32_t now)
{
    struct vs_state *s = vs_state();
    struct vs_pattern *p = pat();
    char b[40], n[8];
    scopy(b, "PAT ", sizeof b); sint(n, s->current + 1, 2); scat(b, n, sizeof b);
    if (vs_pattern_pending() != 0xff && ((now / 200) & 1)) {
        scat(b, ">", sizeof b); sint(n, (int)vs_pattern_pending() + 1, 2); scat(b, n, sizeof b);
    }
    int ex = top(b, now);
    {   unsigned se, sb; vs_song_status(&se, &sb);
        if (se != 0xffu) { scopy(b, "S", sizeof b); sint(n, (int)se + 1, 1); scat(b, n, sizeof b);
                           scat(b, ".", sizeof b); sint(n, (int)sb + 1, 1); scat(b, n, sizeof b);
                           chip(ex + 4, 5, b, 1, 1); } }

    const int gx = 61, cw = 11, rh = 19;
    for (int t = 0; t < VS_TRACKS; ++t) {
        int y = TOP + t * rh, len = track_len(t);
        int muted = s->mute >> t & 1, sel = t == ui.track, hit = vs_track_activity(t) > 120;
        if (sel) vs_gfx_rect(1, y - 1, 56, rh - 1, hit && !muted ? HOT : INK);
        uint8_t nc = sel ? C_BLACK : muted ? FAINT : hit ? HOT : INK2;
        vs_gfx_text_bold(4, y + 1, vs_track_name(t), nc, 2);
        if (muted) vs_gfx_rect(3, y + 8, 52, 2, sel ? C_BLACK : C_V7);
        unsigned pos = vs_track_position(t);
        uint64_t locked = 0;
        for (int k = 0; k < VS_LOCKS; ++k) {
            const struct vs_lock *l = &s->lock[s->current][k];
            if (l->step < VS_MAX_STEPS && l->track == t) locked |= (uint64_t)1 << l->step;
        }
        for (int i = 0; i < 16; ++i) {
            int st = ui.step_page * 16 + i, x = gx + i * cw + (i >> 2);   /* a pixel between beats */
            if (st >= len) { vs_gfx_rect(x + 3, y + 7, 3, 2, C_V2); continue; }
            uint8_t v = p->steps[t][st];
            int head = vs_running() && (int)pos == st;
            if (v & VS_STEP_ON) {
                uint8_t c = (v & VS_STEP_ACCENT) ? INK : FILL;
                if (muted) c = C_V4;
                if (head) c = HOT;
                vs_gfx_rect(x, y, cw - 2, rh - 3, c);
                int r = (int)((v >> 2) & 3u);
                for (int k = 0; k < r; ++k) vs_gfx_hline(x + 2, y + 2 + k * 3, cw - 6, C_BLACK);
                if (v >> 4) vs_gfx_rect(x + cw - 4, y + 13 - (v >> 4) / 2, 2, 1 + (v >> 4) / 2, C_BLACK);
                if (locked >> st & 1u) vs_gfx_rect(x + 1, y + rh - 7, 3, 3, C_BLACK);
            } else {
                vs_gfx_frame(x, y, cw - 2, rh - 3, (i & 3) == 0 ? C_V6 : C_V3);
                if (head) vs_gfx_rect(x + 1, y + 1, cw - 4, rh - 5, C_V7);
            }
        }
    }
    /* which 16 of the track's 64 steps are shown */
    int ry = TOP + 8 * rh + 2;
    sint(b, ui.step_page * 16 + 1, 1); scat(b, "-", sizeof b); sint(n, ui.step_page * 16 + 16, 1); scat(b, n, sizeof b);
    vs_gfx_text_bold(4, ry, b, INK2, 1);
    for (int pg = 0; pg < 4; ++pg) {
        int x = gx + pg * 45, len = track_len(ui.track);
        int used = len - pg * 16; if (used < 0) used = 0; if (used > 16) used = 16;
        vs_gfx_rect(x, ry + 2, 41, 4, C_V2);
        if (used) vs_gfx_rect(x, ry + 2, used * 41 / 16, 4, pg == ui.step_page ? INK : C_V6);
    }
    dotted(0, ry + 11, VS_W, C_V3);
    /* the Magic Maker, under the grid */
    mm_eyes(12, ry + 17, 4, 3, 3, 10, now);
    mm_words(26, 0, ry + 15, 10, 3, INK2, now);
    /* the footer shows what the four knobs do here, with their values */
    static const uint8_t quick[4] = { VS_DRIVE, VS_DTYPE, VS_DECAY, VS_TUNE };
    static const char *const tag[4] = { "DRV ", "", "DEC ", "" };
    b[0] = 0;
    for (int k = 0; k < 4; ++k) {
        char v[8]; vs_param_format((unsigned)ui.track, quick[k], v);
        if (k) scat(b, "  ", sizeof b);
        scat(b, tag[k], sizeof b); scat(b, v, sizeof b);
    }
    bottom(now, b);
}

/* --- knob rows: the sound, FX and GLOBAL pages --- */
static void knob_row(int k, int y0, int h, const char *label, const char *value, int v, int max, int locked)
{
    int big = h >= 44, vs = 3;
    char kt[2] = { (char)('1' + k), 0 };
    int lw = vs_gfx_text_bold_width(label, 2);
    int vw = vs_gfx_text_bold_width(value, 3);
    if (14 + lw + 10 + vw > VS_W - 4) { vs = 2; vw = vs_gfx_text_bold_width(value, 2); }
    int vy = y0 + (big ? 4 : 2), ly = vy + (vs == 3 ? 6 : 2);
    vs_gfx_text(4, ly + 4, kt, DIM, 1);
    vs_gfx_text_bold(14, ly, label, INK2, 2);
    vs_gfx_text_bold(VS_W - 4 - vw, vy + (vs == 3 ? 0 : 4), value, locked ? HOT : INK, vs);
    if (locked) chip(14 + lw + 6, ly + 2, "LOCK", 1, 1);
    meter(4, vy + 28, VS_W - 8, big ? 6 : 4, v, max, 1);
    dotted(0, y0 + h - 2, VS_W, C_V3);
}

/* The dirt transfer curve, live, and what SHAPE is doing. */
static void curve_box(int track, int y0, int h)
{
    int x0 = 4, pw = h - 4, px0 = x0 + 2, py0 = y0 + 2, mid = py0 + pw / 2;
    vs_gfx_frame(x0, y0, pw + 4, h, C_V5);
    dotted(px0, mid, pw, C_V3);
    for (int y = 0; y < pw; y += 3) vs_gfx_pixel(px0 + pw / 2, py0 + y, C_V3);
    vs_curve_request(track);
    int8_t pts[64];
    unsigned type = vs_curve_read(pts);
    int lx = -1, ly = 0;
    for (int i = 0; i < 64; ++i) {
        int x = px0 + i * (pw - 1) / 63;
        int sy = mid - pts[i] * (pw / 2 - 1) / 100;
        if (lx >= 0) { vs_gfx_line(lx, ly, x, sy, INK); vs_gfx_line(lx, ly + 1, x, sy + 1, FILL); }
        lx = x; ly = sy;
    }
    static const char *const shape_text[VS_NDIST] = { "KNEE", "DEAD ZONE", "FOLDS", "HALF>FULL", "SPUTTER", "ROOT" };
    int tx = x0 + pw + 12;
    vs_gfx_text(tx, y0 + 4, "SHAPE", DIM, 1);
    vs_gfx_text_bold(tx, y0 + 17, shape_text[type < VS_NDIST ? type : 0], INK, 2);
}

static void knob_page(const char *title, const char *page, int npages, int cur, int curve_track, int curve,
                      const char *const label[4], char value[4][8], const int v[4], unsigned locked, uint32_t now)
{
    int ex = top(title, now);
    int cw = chip(ex + 6, 3, page, 1, 2);
    char b[8], n[4]; sint(b, cur + 1, 1); scat(b, "/", sizeof b); sint(n, npages, 1); scat(b, n, sizeof b);
    vs_gfx_text(ex + 6 + cw + 4, 10, b, DIM, 1);
    int h = curve ? 37 : 48;
    for (int k = 0; k < 4; ++k) knob_row(k, TOP + k * h, h, label[k], value[k], v[k], 127, locked >> k & 1u);
    if (curve) curve_box(curve_track, TOP + 4 * h + 2, BOT - (TOP + 4 * h) - 4);
}

static void draw_sound(uint32_t now)
{
    struct vs_state *s = vs_state();
    const char *label[4]; char value[4][8]; int v[4]; unsigned locked = 0;
    for (int k = 0; k < 4; ++k) {
        int p = ui.sound_page * 4 + k;
        int val = s->param[ui.track][p];
        if (ui.hold_key >= 0 && ui.hold_track == ui.track) {
            int lv = vs_lock_get(s->current, (unsigned)ui.hold_step, (unsigned)ui.track, (unsigned)p);
            if (lv >= 0) { val = lv; locked |= 1u << k; }
        }
        label[k] = vs_param_name((unsigned)p);
        vs_value_format((unsigned)ui.track, (unsigned)p, val, value[k]);
        v[k] = val;
    }
    knob_page(vs_track_name(ui.track), sound_pages[ui.sound_page], N_SOUND, ui.sound_page,
              ui.track, ui.sound_page == 5 || ui.sound_page == 6, label, value, v, locked, now);
    bottom(now, ui.hold_key >= 0 ? "K1-K4: LOCK THIS STEP" : "ENV: NEXT PAGE  K1-K4 EDIT");
}

static void draw_fx(uint32_t now)
{
    struct vs_state *s = vs_state();
    const char *label[4]; char value[4][8]; int v[4];
    for (int k = 0; k < 4; ++k) {
        int p = ui.fx_page * 4 + k;
        label[k] = vs_mparam_name((unsigned)p);
        vs_mparam_format((unsigned)p, value[k]);
        v[k] = s->mparam[p];
    }
    knob_page("FX", fx_pages[ui.fx_page], N_FX, ui.fx_page, -1, ui.fx_page >= 3, label, value, v, 0, now);
    bottom(now, "FX: NEXT PAGE  K1-K4 EDIT");
}

static void draw_glo(uint32_t now)
{
    struct vs_state *s = vs_state();
    top("GLOBAL", now);
    char v[8];
    int shown = vs_pattern_pending() != 0xff ? (int)vs_pattern_pending() : s->current;
    sint(v, s->mparam[VS_M_TEMPO], 1);   knob_row(0, TOP, 37, "TEMPO", v, s->mparam[VS_M_TEMPO] - 40, 210, 0);
    vs_mparam_format(VS_M_SWING, v);     knob_row(1, TOP + 37, 37, "SWING", v, s->mparam[VS_M_SWING], 127, 0);
    sint(v, track_len(ui.track), 1);     knob_row(2, TOP + 74, 37, "LENGTH", v, track_len(ui.track), 64, 0);
    sint(v, shown + 1, 2);               knob_row(3, TOP + 111, 37, "PATTERN", v, shown, 15, 0);
    for (int i = 0; i < VS_PATTERNS; ++i) {           /* the pattern map */
        int x = 4 + (i % 8) * 29, y = TOP + 151 + (i / 8) * 22;
        int used = 0;
        for (int t = 0; t < VS_TRACKS && !used; ++t)
            for (int k = 0; k < VS_MAX_STEPS; ++k) if (s->pattern[i].steps[t][k]) { used = 1; break; }
        int cur = i == s->current;
        if (cur) vs_gfx_rect(x, y, 27, 20, INK);
        else if (used) vs_gfx_rect(x, y, 27, 20, C_V3);
        if (i == (int)vs_pattern_pending() && ((now / 200) & 1)) vs_gfx_frame(x, y, 27, 20, HOT);
        else if (!cur && !used) vs_gfx_frame(x, y, 27, 20, C_V3);
        char n[4]; sint(n, i + 1, 2);
        vs_gfx_text_bold(x + 14 - vs_gfx_text_bold_width(n, 1) / 2, y + 6, n, cur ? C_BLACK : used ? INK : DIM, 1);
    }
    bottom(now, "HOME+KEY: PATTERN  SAVE: STORE");
}

/* --- FILES: one slot per row, like a preset list --- */
static void draw_files(uint32_t now)
{
    struct vs_state *s = vs_state();
    static int file_top;
    if (!ui.slots_known) files_refresh();
    top("FILES", now);
    char nm[VS_NAME_LEN + 1];
    for (int i = 0; i < VS_NAME_LEN; ++i) nm[i] = s->name[i];
    nm[VS_NAME_LEN] = 0;
    vs_gfx_text(4, TOP + 4, "NAME", DIM, 1);
    vs_gfx_text_bold(32, TOP, nm, INK, 2);
    if ((now / 250u) & 1u) vs_gfx_rect(32 + ui.name_pos * 13, TOP + 17, 11, 2, HOT);
    char in[8]; scopy(in, "NEW", sizeof in);
    if (s->slot < VS_SLOTS) { scopy(in, "IN ", sizeof in); char n[4]; sint(n, s->slot + 1, 2); scat(in, n, sizeof in); }
    vs_gfx_text(VS_W - 4 - vs_gfx_text_width(in, 1), TOP + 4, in, s->slot < VS_SLOTS ? INK2 : DIM, 1);
    dotted(0, TOP + 22, VS_W, C_V3);
    const int rows = 7, rh = 22, ly = TOP + 25;
    if (ui.file_cur < file_top) file_top = ui.file_cur;
    if (ui.file_cur >= file_top + rows) file_top = ui.file_cur - rows + 1;
    for (int r = 0; r < rows; ++r) {
        int i = file_top + r, y = ly + r * rh, sel = i == ui.file_cur;
        if (sel) vs_gfx_rect(0, y, VS_W - 6, rh - 2, INK);
        char n[4]; sint(n, i + 1, 2);
        vs_gfx_text_bold(4, y + 2, n, sel ? C_BLACK : DIM, 2);
        if (ui.slot_used[i]) vs_gfx_text_bold(36, y + 2, ui.slot_name[i], sel ? C_BLACK : INK2, 2);
        else vs_gfx_text_bold(36, y + 2, "- - -", sel ? C_BLACK : FAINT, 2);
        if (i == s->slot) vs_gfx_rect(VS_W - 16, y + 7, 5, 5, sel ? C_BLACK : FILL);
        if (!sel) dotted(0, y + rh - 1, VS_W - 6, C_V2);
    }
    /* scroll bar */
    vs_gfx_rect(VS_W - 3, ly, 2, rows * rh, C_V2);
    vs_gfx_rect(VS_W - 3, ly + file_top * rows * rh / VS_SLOTS, 2, rows * rows * rh / VS_SLOTS, INK2);
    static const char *const soft[4] = { "1 LOAD", "2 SAVE", "3 CLEAR", "4 NEW" };
    for (int k = 0; k < 4; ++k) {
        int armed = ui.confirm_key == k && (int32_t)(ui.confirm_until - now) > 0;
        chip(4 + k * 59, ly + rows * rh + 2, soft[k], armed && ((now / 150u) & 1u), 1);
    }
    bottom(now, "K1 SLOT  K3/K4 NAME  SAVE: STORE");
}

/* --- BASS (SCL tap) and MIXER (ARP tap): one track per row --- */
static void draw_faders(uint32_t now, int mix)
{
    struct vs_state *s = vs_state();
    int ex = top(mix ? "MIXER" : "BASS", now);
    vs_gfx_text(ex + 8, 10, mix ? "LEVELS" : "LOW END", DIM, 1);
    int bank = ui.track & ~3;
    const int rh = 24;
    for (int t = 0; t < VS_TRACKS; ++t) {
        int y = TOP + t * rh, inb = t >= bank && t < bank + 4, sel = t == ui.track;
        int v = mix ? s->param[t][VS_LEVEL] : s->bass[t];
        if (sel) vs_gfx_rect(1, y + 1, 56, rh - 4, INK);
        vs_gfx_text_bold(4, y + 3, vs_track_name(t), sel ? C_BLACK : inb ? INK2 : DIM, 2);
        if (inb) { char k[3] = { 'K', (char)('1' + t - bank), 0 }; vs_gfx_text(62, y + 7, k, DIM, 1); }
        meter(78, y + 6, 100, 8, v, 127, inb);
        if (mix) {                                                   /* live meter */
            int a = (int)vs_track_activity(t) * 100 / 255;
            if (a) vs_gfx_rect(78, y + 16, a, 2, a > 75 ? HOT : C_V8);
        }
        char b[8];
        if (mix) vs_param_format((unsigned)t, VS_LEVEL, b);
        else {   /* low-shelf gain 1 + v^2/5376, shown in whole dB */
            static const uint16_t db[13] = { 100, 112, 126, 141, 158, 178, 200, 224, 251, 282, 316, 355, 398 };
            int g = 100 + v * v * 100 / 5376, d = 0;
            while (d < 12 && g >= (db[d] + db[d + 1]) / 2) ++d;
            b[0] = '+'; sint(b + 1, d, 1);
        }
        vs_gfx_text_bold(VS_W - 4 - vs_gfx_text_bold_width(b, 2), y + 3, b, inb ? INK : DIM, 2);
        dotted(0, y + rh - 1, VS_W, C_V2);
    }
    bottom(now, mix ? "K1-K4 LEVEL  TRACK: BANK" : "K1-K4 BASS  TRACK: BANK");
}

/* --- SENDS (LFO tap): which tracks reach the FX, and how much of each --- */
static void draw_sends(uint32_t now)
{
    struct vs_state *s = vs_state();
    int ex = top("SENDS", now);
    vs_gfx_text(ex + 8, 10, "FX ROUTING", DIM, 1);
    const int rh = 24;
    for (int t = 0; t < VS_TRACKS; ++t) {
        int y = TOP + t * rh, sel = t == ui.track, on = s->fx_on >> t & 1;
        if (sel) vs_gfx_rect(1, y + 1, 56, rh - 4, INK);
        vs_gfx_text_bold(4, y + 3, vs_track_name((unsigned)t), sel ? C_BLACK : INK2, 2);
        if (on) vs_gfx_rect(61, y + 4, 25, 13, FILL); else vs_gfx_frame(61, y + 4, 25, 13, C_V5);
        vs_gfx_text_center(74, y + 7, on ? "ON" : "OFF", on ? C_BLACK : DIM, 1);
        for (int e = 0; e < 3; ++e) {                          /* chorus, delay, reverb */
            int x = 92 + e * 49;
            char l[2] = { "CDR"[e], 0 };
            vs_gfx_text(x, y + 7, l, sel ? INK : DIM, 1);
            meter(x + 8, y + 6, 37, 9, s->param[t][VS_CHO + e], 127, on);
        }
        dotted(0, y + rh - 1, VS_W, C_V2);
    }
    bottom(now, "KEYS 1-8 ON/OFF  K1-3 C D R");
}

/* --- SONG (GLO twice) --- */
static void draw_song(uint32_t now)
{
    struct vs_state *s = vs_state();
    unsigned pe, pb; vs_song_status(&pe, &pb);
    int ex = top("SONG", now);
    chip(ex + 6, 5, s->song_on ? (s->song_stop ? "ON: STOPS" : "ON: LOOPS") : "OFF", s->song_on, 1);
    const int rows = 8, rh = 20;
    int focus = ui.song_cur;
    if (focus < ui.song_top) ui.song_top = focus;
    if (focus >= ui.song_top + rows) ui.song_top = focus - rows + 1;
    int total = 0;
    for (int i = 0; i < s->song_len; ++i) total += s->song[i].bars;
    for (int r = 0; r < rows; ++r) {
        int i = ui.song_top + r, y = TOP + r * rh;
        if (i >= s->song_len) {
            if (i == 0) { vs_gfx_text_bold(4, y + 6, "EMPTY", INK2, 2); vs_gfx_text(4, y + 26, "KEY 1 ADDS THIS PATTERN", DIM, 1); }
            break;
        }
        const struct vs_song_step *e = &s->song[i];
        int cur = i == ui.song_cur, play = (unsigned)i == pe;
        if (cur) vs_gfx_rect(0, y, VS_W, rh - 2, INK);
        uint8_t tc = cur ? C_BLACK : INK2;
        char b[24], n[4];
        sint(n, i + 1, 2); vs_gfx_text_bold(4, y + 1, n, cur ? C_BLACK : i == ui.song_from ? FILL : DIM, 2);
        if (play) for (int k = 0; k < 5; ++k) vs_gfx_vline(32 + k, y + 4 + k, 10 - 2 * k, cur ? C_BLACK : HOT);
        scopy(b, "PAT ", sizeof b); sint(n, e->pattern + 1, 2); scat(b, n, sizeof b);
        vs_gfx_text_bold(42, y + 1, b, tc, 2);
        scopy(b, "X", sizeof b); sint(n, e->bars, 1); scat(b, n, sizeof b);
        vs_gfx_text_bold(128, y + 1, b, tc, 2);
        int bw = 60, x = VS_W - 4 - bw;               /* bars: progress while it plays */
        vs_gfx_rect(x, y + 6, bw, 5, cur ? C_V4 : C_V2);
        if (play) vs_gfx_rect(x, y + 6, (int)(pb + 1) * bw / e->bars, 5, cur ? C_BLACK : FILL);
        else vs_gfx_rect(x, y + 6, (e->bars > 16 ? 16 : e->bars) * bw / 16, 5, cur ? C_V9 : C_V6);
        if (!cur) dotted(0, y + rh - 1, VS_W, C_V2);
    }
    char b[32], n[8];
    int secs = total * 240 / (s->mparam[VS_M_TEMPO] ? s->mparam[VS_M_TEMPO] : 120);
    sint(n, s->song_len, 1); scopy(b, n, sizeof b); scat(b, s->song_len == 1 ? " ENTRY  " : " ENTRIES  ", sizeof b);
    sint(n, total, 1); scat(b, n, sizeof b); scat(b, " BARS  ", sizeof b);
    sint(n, secs / 60, 1); scat(b, n, sizeof b); scat(b, ":", sizeof b); sint(n, secs % 60, 2); scat(b, n, sizeof b);
    vs_gfx_text(4, TOP + rows * rh + 4, b, INK2, 1);
    vs_gfx_text(4, TOP + rows * rh + 16, "K1 ENTRY K2 PAT K3 BARS K4 END", DIM, 1);
    bottom(now, "1 ADD 2 DEL 3 ON/OFF 4 START HERE");
}

/* Corner marks around a box, like a viewfinder. */
static void brackets(int x0, int y0, int x1, int y1, int len, uint8_t c)
{
    vs_gfx_rect(x0, y0, len, 2, c); vs_gfx_rect(x0, y0, 2, len, c);
    vs_gfx_rect(x1 - len, y0, len, 2, c); vs_gfx_rect(x1 - 2, y0, 2, len, c);
    vs_gfx_rect(x0, y1 - 2, len, 2, c); vs_gfx_rect(x0, y1 - len, 2, len, c);
    vs_gfx_rect(x1 - len, y1 - 2, len, 2, c); vs_gfx_rect(x1 - 2, y1 - len, 2, len, c);
}

static void title_block(int y, int jitter)
{
    int w = vs_gfx_text_bold_width("VELVET", 3);
    vs_gfx_text_bold(VS_W / 2 - w / 2 + jitter, y, "VELVET", INK, 3);
    vs_gfx_text_bold(VS_W / 2 - w / 2 - jitter, y + 28, "STATIC", FILL, 3);
}

/* --- HOME: a title card where the Magic Maker watches and talks --- */
static void draw_home(uint32_t now)
{
    int peak = (int)vs_output_peak();
    brackets(20, 30, VS_W - 20, 118, 12, C_V7);
    int jitter = ui.possessed || (vs_gfx_rand() % 40u) == 0 ? (int)(vs_gfx_rand() % 3u) - 1 : 0;
    title_block(40, jitter);
    vs_gfx_text_center(VS_W / 2, 100, "INDUSTRIAL FM DRUMS", DIM, 1);
    mm_eyes(VS_W / 2, 134, 16, 7, 22, 26, now);
    /* a level line that breathes with the output */
    int lw = 40 + peak * 160 / 255;
    vs_gfx_rect(VS_W / 2 - lw / 2, 176, lw, 2, peak > 180 ? HOT : FILL);
    mm_words(0, VS_W / 2, 186, 11, 3, INK2, now);
    bottom(now, "HOME: BACK TO THE GRID");
    vs_crt_state.shake = vs_track_activity(0) > 220 ? (int)(vs_gfx_rand() % 3u) - 1 : 0;
}

/* --- Boot: the title, then it burns away --- */
static void draw_boot(uint32_t now)
{
    uint32_t t = now - ui.boot_start;
    vs_gfx_clear(C_BLACK);
    int burn = t > 1700u;
    uint32_t bt = burn ? t - 1700u : 0;
    if (t < 1700u) {   /* a little static settles as it comes up */
        int n = (int)(1700u - t) / 2;
        for (int i = 0; i < n; ++i) {
            uint32_t r = vs_gfx_rand();
            vs_fb[(int)((r >> 8) % (uint32_t)(VS_W * VS_H))] = (r & 3u) ? C_S1 : C_S2;
        }
    }
    if (bt < 1400u) {
        int open = t < 300u ? (int)t * 100 / 300 : 100;           /* brackets close in on the title */
        int dx = (100 - open) * 30 / 100;
        brackets(28 - dx, 76 - dx, VS_W - 28 + dx, 160 + dx, 12, burn ? C_V5 : C_V7);
        title_block(86, (vs_gfx_rand() % (burn ? 3u : 9u) == 0) ? (int)(vs_gfx_rand() % 5u) - 2 : 0);
        if (!burn) vs_gfx_text_center(VS_W / 2, 146, "INDUSTRIAL FM DRUMS", DIM, 1);
    }
    if (!fire_ready) {   /* first boot frame: the scratch may hold the loaded save */
        for (int i = 0; i < FIRE_W * FIRE_H; ++i) fire[i] = 0;
        fire_step_at = now; fire_ready = 1;
    }
    while ((int32_t)(now - fire_step_at) >= 30) {
        fire_step_at += 30u;
        if (burn && bt < 1500u) {
            uint32_t chance = bt * 255u / 900u; if (chance > 255u) chance = 255u;
            for (int y = 27; y < 50; ++y)
                for (int x = 0; x < FIRE_W; ++x) {
                    uint8_t c = vs_fb[(y * FIRE_S + 1) * VS_W + x * FIRE_S + 1];
                    if ((c == INK || c == FILL) && (vs_gfx_rand() & 255u) < chance) fire[y * FIRE_W + x] = 15;
                }
            for (int x = 0; x < FIRE_W; ++x) fire[(FIRE_H - 1) * FIRE_W + x] = (uint8_t)(bt > 300u ? 15 : bt / 20u);
        } else if (burn) {
            for (int x = 0; x < FIRE_W; ++x)
                if (fire[(FIRE_H - 1) * FIRE_W + x]) --fire[(FIRE_H - 1) * FIRE_W + x];
        }
        fire_step();
    }
    for (int y = 0; y < FIRE_H; ++y)
        for (int x = 0; x < FIRE_W; ++x) {
            uint8_t h = fire[y * FIRE_W + x];
            if (h) vs_gfx_rect(x * FIRE_S, y * FIRE_S, FIRE_S, FIRE_S, fire_color[h]);
        }
    if (t > 3300u) vs_gfx_text_center(VS_W / 2, 200, "ALL GRIDS LEAD BACK HERE", INK2, 1);
}

void vs_ui_draw(uint32_t now)
{
    ++ui.frame;
    if (ui.boot_start == 0xffffffffu) ui.boot_start = now;
    vs_crt_state.roll_y = (int)((now / 14) % 320) - 40;
    vs_crt_state.flicker = 0;
    vs_crt_state.invert = (int32_t)(ui.seam_until - now) > 0 && ((now / 90u) % 3u) != 0;
    vs_crt_state.shake = 0;
    int run = vs_running();
    if (ui.was_running && !run) ui.stopped_at = now;
    if (!ui.stopped_at) ui.stopped_at = now;
    ui.was_running = run;
    if (run) ui.ever_played = 1;
    if (ui.view == VIEW_BOOT) { draw_boot(now); return; }
    vs_gfx_clear(C_BLACK);
    switch (ui.view) {
    case VIEW_SEQ: draw_seq(now); break;
    case VIEW_SOUND: draw_sound(now); break;
    case VIEW_FX: draw_fx(now); break;
    case VIEW_FILE: draw_files(now); break;
    case VIEW_BASS: draw_faders(now, 0); break;
    case VIEW_MIX: draw_faders(now, 1); break;
    case VIEW_SENDS: draw_sends(now); break;
    case VIEW_SONG: draw_song(now); break;
    case VIEW_USHER: draw_home(now); break;
    default: draw_glo(now); break;
    }
    if (ui.possessed) {
        vs_crt_state.shake = (vs_gfx_rand() & 3u) ? 0 : (int)(vs_gfx_rand() % 5u) - 2;
        if ((vs_gfx_rand() & 31u) == 0) vs_crt_state.invert ^= 1;
    }
}
