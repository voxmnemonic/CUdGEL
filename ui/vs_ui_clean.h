/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Velvet Static, readability look ("VELVET STATIC CLEAN").
 *
 * Included by vs_ui.c in place of the velvet-and-static drawing when the
 * build sets VS_UI_CLEAN. Only drawing lives here: the panel logic, pages
 * and controls are the same as the main firmware.
 *
 * Two colors, flat: black type on red. Each screen shows one thing: the
 * grid shows only the selected track, a sound page only the parameter of
 * the knob turned last, the mixer only the bank the knobs move. Kept from
 * the main look: the Magic Maker's lines typing out under the grid and the
 * parameters, his eyes on HOME, the burning boot title, the transport eye,
 * track names that flare on a hit, Possession's shake and the seam. */

#define BG    C_RED     /* the whole palette is black and this one red */
#define INK   C_BLACK

/* --- basics --- */
static void dotted(int x, int y, int w)
{
    for (int i = 0; i < w; i += 3) vs_gfx_pixel(x + i, y, INK);
}
static void frame2(int x, int y, int w, int h, uint8_t c)
{
    vs_gfx_frame(x, y, w, h, c); vs_gfx_frame(x + 1, y + 1, w - 2, h - 2, c);
}
static int bold_right(int xr, int y, const char *s, uint8_t c, int scale)
{
    return vs_gfx_text_bold(xr - vs_gfx_text_bold_width(s, scale), y, s, c, scale);
}
/* A framed tag, or a solid one when on. Returns its width. */
static int chip(int x, int y, const char *s, int on, int scale)
{
    int w = vs_gfx_text_bold_width(s, scale) + 6, h = 8 * scale + 4;
    if (on) vs_gfx_rect(x, y, w, h, INK);
    else vs_gfx_frame(x, y, w, h, INK);
    vs_gfx_text_bold(x + 3, y + 2, s, on ? BG : INK, scale);
    return w;
}
/* One flat bar: an outline, filled to the value. */
static void bar(int x, int y, int w, int h, int v, int max, uint8_t c)
{
    frame2(x, y, w, h, c);
    int f = max > 0 ? v * w / max : 0;
    if (f > w) f = w;
    if (f > 0) vs_gfx_rect(x, y, f, h, c);
}

/* Header: small heavy type on the left, the eye and the tempo on the right. */
static void top(const char *left, uint32_t now)
{
    vs_gfx_text_bold(4, 4, left, INK, 1);
    char b[8]; sint(b, vs_state()->mparam[VS_M_TEMPO], 1);
    int w = vs_gfx_text_bold_width(b, 1);
    vs_gfx_text_bold(VS_W - 4 - w, 4, b, INK, 1);
    int ex = VS_W - 4 - w - 10, ey = 7;          /* the eye: open and blinking while running */
    vs_gfx_hline(ex - 5, ey, 11, INK);
    if (vs_running() && (now / 120) % 16 != 0) {
        vs_gfx_rect(ex - 2, ey - 2, 5, 5, INK); vs_gfx_rect(ex - 1, ey - 1, 3, 3, BG); vs_gfx_pixel(ex, ey, INK);
    }
    vs_gfx_hline(0, 15, VS_W, INK);
}

static void bottom(uint32_t now, const char *hint)
{
    vs_gfx_rect(0, 224, VS_W, 16, BG);
    int x0 = 0;
    if (ui.live) { vs_gfx_rect(0, 225, 34, 15, INK); vs_gfx_text_bold(4, 229, "LIVE", BG, 1); x0 = 36; }
    if ((int32_t)(ui.notice_until - now) > 0 && ui.notice[0]) {     /* notices: a solid bar */
        vs_gfx_rect(x0, 225, VS_W - x0, 15, INK);
        vs_gfx_text_center((x0 + VS_W) / 2, 229, ui.notice, BG, 1);
    } else {
        vs_gfx_hline(0, 224, VS_W, INK);
        vs_gfx_text_center((x0 + VS_W) / 2, 229, hint, INK, 1);
    }
}

/* --- The Magic Maker's words, typed out a letter at a time ---
 * wrap > 0: his line breaks become spaces and the text wraps at that many
 * characters, left-aligned at x (a flourish under a page); wrap == 0: his
 * own line breaks, centered. */
static void mm_words(int x, int y, int lh, int max_lines, int wrap, uint8_t c, uint32_t now)
{
    int speaking;
    const char *say = usher_say(now, &speaking);
    static const char *shown; static uint32_t shown_at;
    if (say != shown) { shown = say; shown_at = now; }
    int reveal = (int)((now - shown_at) / 40u);
    char ln[3][40]; int len[3] = { 0, 0, 0 }, nl = 0, brk = 0;
    if (max_lines > 3) max_lines = 3;
    for (const char *p = say; *p && nl < max_lines;) {          /* lay the whole line out first */
        if (*p == ' ' || *p == '\n') { brk |= *p == '\n'; ++p; continue; }
        int wl = 0;
        while (p[wl] && p[wl] != ' ' && p[wl] != '\n') ++wl;
        if (len[nl] && (wrap ? len[nl] + 1 + wl > wrap : brk)) { if (++nl >= max_lines) break; }
        else if (len[nl]) ln[nl][len[nl]++] = ' ';
        for (int k = 0; k < wl && len[nl] < 39; ++k) ln[nl][len[nl]++] = p[k];
        p += wl; brk = 0;
    }
    int lines = nl < max_lines ? nl + 1 : max_lines, left = reveal, cursor = 0;
    for (int i = 0; i < lines; ++i) {                            /* then show what is typed so far */
        int n = len[i] < left ? len[i] : (left > 0 ? left : 0);
        int lx = wrap ? x : VS_W / 2 - (len[i] * 6 - 1) / 2;
        ln[i][n] = 0;
        int ex = vs_gfx_text(lx, y + i * lh, ln[i], c, 1);
        if (!cursor && n < len[i]) {
            cursor = 1;
            if ((now / 120u) & 1u) vs_gfx_rect(ex, y + i * lh + 7, 5, 1, c);
        }
        left -= len[i];
    }
}

/* --- SEQ: the selected track only --- */
static void draw_seq(uint32_t now)
{
    struct vs_state *s = vs_state();
    struct vs_pattern *p = pat();
    int t = ui.track, len = track_len(t), muted = s->mute >> t & 1;
    char b[40], n[8];
    scopy(b, "PAT ", sizeof b); sint(n, s->current + 1, 2); scat(b, n, sizeof b);
    if (vs_pattern_pending() != 0xff && ((now / 200) & 1)) {
        scat(b, ">", sizeof b); sint(n, (int)vs_pattern_pending() + 1, 2); scat(b, n, sizeof b);
    }
    scat(b, "   STEPS ", sizeof b); sint(n, ui.step_page * 16 + 1, 1); scat(b, n, sizeof b);
    scat(b, "-", sizeof b); sint(n, ui.step_page * 16 + 16, 1); scat(b, n, sizeof b);
    {   unsigned se, sb; vs_song_status(&se, &sb);
        if (se != 0xffu) { scat(b, "  S", sizeof b); sint(n, (int)se + 1, 1); scat(b, n, sizeof b);
                           scat(b, ".", sizeof b); sint(n, (int)sb + 1, 1); scat(b, n, sizeof b); } }
    top(b, now);

    /* the track, big; it flares (inverts) on a hit */
    int hit = !muted && vs_track_activity((unsigned)t) > 120;
    if (hit) vs_gfx_rect(0, 18, 146, 40, INK);
    sint(n, t + 1, 1);
    vs_gfx_text_bold(4, 24, n, hit ? BG : INK, 4);
    vs_gfx_text_bold(36, 24, vs_track_name((unsigned)t), hit ? BG : INK, 4);
    if (muted) chip(VS_W - 4 - vs_gfx_text_bold_width("MUTED", 2) - 6, 26, "MUTED", 1, 2);
    else {
        scopy(b, "TRACK ", sizeof b); sint(n, t + 1, 1); scat(b, n, sizeof b); scat(b, "/8", sizeof b);
        bold_right(VS_W - 4, 28, b, INK, 1);
        scopy(b, "LEN ", sizeof b); sint(n, len, 1); scat(b, n, sizeof b);
        bold_right(VS_W - 4, 42, b, INK, 1);
    }
    dotted(0, 60, VS_W);

    unsigned pos = vs_track_position((unsigned)t);
    uint64_t locked = 0;
    for (int k = 0; k < VS_LOCKS; ++k) {
        const struct vs_lock *l = &s->lock[s->current][k];
        if (l->step < VS_MAX_STEPS && l->track == t) locked |= (uint64_t)1 << l->step;
    }
    const int cw = 26, ch = 34;
    for (int i = 0; i < 16; ++i) {
        int st = ui.step_page * 16 + i, x = 6 + (i & 7) * 29, y = 72 + (i >> 3) * 58;
        if ((i & 3) == 0) { sint(n, st + 1, 1); vs_gfx_text(x, y + ch + 8, n, INK, 1); }
        if (st >= len) { vs_gfx_rect(x + cw / 2 - 2, y + ch / 2 - 2, 4, 4, INK); continue; }
        uint8_t v = p->steps[t][st];
        if (v & VS_STEP_ON) {
            vs_gfx_rect(x, y, cw, ch, INK);
            int r = (int)((v >> 2) & 3u);
            for (int k = 0; k < r; ++k) vs_gfx_rect(x + 4, y + 6 + k * 6, cw - 8, 2, BG);          /* ratchets */
            if (v >> 4) vs_gfx_rect(x + cw - 6, y + ch - 4 - (v >> 4) * 2, 3, (v >> 4) * 2, BG);    /* note */
            if (locked >> st & 1u) vs_gfx_rect(x + 3, y + ch - 7, 4, 4, BG);                        /* locks */
            if (v & VS_STEP_ACCENT) vs_gfx_rect(x, y - 6, cw, 3, INK);
        } else {
            frame2(x, y, cw, ch, INK);
        }
        if (vs_running() && (int)pos == st) vs_gfx_rect(x + cw / 2 - 6, y + ch + 3, 13, 3, INK);   /* playhead */
    }
    /* the Magic Maker, under the steps */
    mm_words(6, 187, 10, 2, 37, INK, now);
    /* which 16 of the 64 */
    for (int pg = 0; pg < 4; ++pg) {
        int x = 6 + pg * 58, used = len - pg * 16;
        if (used < 0) used = 0;
        if (used > 16) used = 16;
        vs_gfx_frame(x, 211, 54, 7, INK);
        if (pg == ui.step_page) vs_gfx_rect(x, 211, 54, 7, INK);
        else if (used) vs_gfx_rect(x + 2, 213, used * 50 / 16, 3, INK);
    }
    bottom(now, "TRACK: NEXT INSTRUMENT");
}

/* --- one parameter: the sound, FX and GLOBAL pages --- */
static void curve_box(int track, int x0, int y0, int w, int h)
{
    frame2(x0, y0, w, h, INK);
    vs_curve_request(track);
    int8_t pts[64];
    (void)vs_curve_read(pts);
    int mid = y0 + h / 2, lx = -1, ly = 0;
    for (int i = 0; i < 64; ++i) {
        int x = x0 + 4 + i * (w - 9) / 63;
        int y = mid - pts[i] * (h / 2 - 5) / 100;
        if (lx >= 0) { vs_gfx_line(lx, ly, x, y, INK); vs_gfx_line(lx, ly + 1, x, y + 1, INK); vs_gfx_line(lx + 1, ly, x + 1, y, INK); }
        lx = x; ly = y;
    }
}

/* k: the knob shown; names: all four, for the tabs. curve: -2 none, else the
 * track whose dirt it plots (-1: the master dirt). */
static void one_param(const char *head, int k, const char *const names[4], const char *value, int v, int max,
                      int locked, int curve, uint32_t now, const char *hint)
{
    top(head, now);
    int ny = 40;
    if (curve != -2) { curve_box(curve, 70, 22, 100, 52); ny = 82; }
    char kt[3] = { 'K', (char)('1' + k), 0 };
    int cx = 4 + chip(4, ny, kt, 1, 1) + 4;
    if (locked) {
        char b[20], n[4]; scopy(b, "LOCK STEP ", sizeof b); sint(n, ui.hold_step + 1, 2); scat(b, n, sizeof b);
        chip(cx, ny, b, 0, 1);
    }
    vs_gfx_text_bold(4, ny + 18, names[k], INK, 3);
    int sc = 6;
    while (sc > 2 && vs_gfx_text_bold_width(value, sc) > VS_W - 8) --sc;
    int vy = ny + (curve != -2 ? 46 : 52);
    bold_right(VS_W - 4, vy, value, INK, sc);
    int by = vy + 8 * sc + 10;
    if (by + 12 > 198) by = 198 - 12;
    bar(4, by, VS_W - 8, 12, v, max, INK);
    if (curve == -2) mm_words(6, by + 21, 11, 2, 37, INK, now);
    /* the four knobs: names where they fit, numbers where they don't */
    char lab[4][12]; int tw = 0;
    for (int i = 0; i < 4; ++i) {
        lab[i][0] = (char)('1' + i); lab[i][1] = ' '; scopy(lab[i] + 2, names[i], 10);
        tw += vs_gfx_text_bold_width(lab[i], 1) + 10;
    }
    if (tw > VS_W - 4) for (int i = 0; i < 4; ++i) lab[i][1] = 0;
    int x = 4;
    for (int i = 0; i < 4; ++i) x += chip(x, 202, lab[i], i == k, 1) + 4;
    bottom(now, hint);
}

static void draw_sound(uint32_t now)
{
    struct vs_state *s = vs_state();
    int k = ui.knob_focus & 3, p = ui.sound_page * 4 + k, val = s->param[ui.track][p], locked = 0;
    if (ui.hold_key >= 0 && ui.hold_track == ui.track) {
        int lv = vs_lock_get(s->current, (unsigned)ui.hold_step, (unsigned)ui.track, (unsigned)p);
        if (lv >= 0) { val = lv; locked = 1; }
    }
    const char *names[4];
    for (int i = 0; i < 4; ++i) names[i] = vs_param_name((unsigned)(ui.sound_page * 4 + i));
    char value[8]; vs_value_format((unsigned)ui.track, (unsigned)p, val, value);
    char head[32], n[4];
    scopy(head, vs_track_name((unsigned)ui.track), sizeof head); scat(head, "  ", sizeof head);
    scat(head, sound_pages[ui.sound_page], sizeof head); scat(head, "  ", sizeof head);
    sint(n, ui.sound_page + 1, 1); scat(head, n, sizeof head); scat(head, "/9", sizeof head);
    int curve = ui.sound_page == 5 || ui.sound_page == 6 ? ui.track : -2;
    one_param(head, k, names, value, val, 127, locked, curve, now,
              ui.hold_key >= 0 ? "K1-K4: LOCK THIS STEP" : "ENV: NEXT PAGE");
}

static void draw_fx(uint32_t now)
{
    struct vs_state *s = vs_state();
    int k = ui.knob_focus & 3, p = ui.fx_page * 4 + k;
    const char *names[4];
    for (int i = 0; i < 4; ++i) names[i] = vs_mparam_name((unsigned)(ui.fx_page * 4 + i));
    char value[8]; vs_mparam_format((unsigned)p, value);
    char head[32], n[4];
    scopy(head, "FX  ", sizeof head); scat(head, fx_pages[ui.fx_page], sizeof head); scat(head, "  ", sizeof head);
    sint(n, ui.fx_page + 1, 1); scat(head, n, sizeof head); scat(head, "/5", sizeof head);
    one_param(head, k, names, value, s->mparam[p], 127, 0, ui.fx_page >= 3 ? -1 : -2, now, "FX: NEXT PAGE");
}

static void draw_glo(uint32_t now)
{
    struct vs_state *s = vs_state();
    static const char *const names[4] = { "TEMPO", "SWING", "LENGTH", "PATTERN" };
    int k = ui.knob_focus & 3, v = 0, max = 127;
    char value[8];
    if (k == 0) { sint(value, s->mparam[VS_M_TEMPO], 1); v = s->mparam[VS_M_TEMPO] - 40; max = 210; }
    else if (k == 1) { vs_mparam_format(VS_M_SWING, value); v = s->mparam[VS_M_SWING]; }
    else if (k == 2) { v = track_len(ui.track); sint(value, v, 1); max = 64; }
    else {
        v = vs_pattern_pending() != 0xff ? (int)vs_pattern_pending() : s->current;
        sint(value, v + 1, 2); max = 15;
        if (vs_pattern_pending() != 0xff && ((now / 200) & 1)) scopy(value, "--", sizeof value);
    }
    one_param("GLOBAL", k, names, value, v, max, 0, -2, now, "HOME+KEY: PATTERN");
}

/* --- BASS (SCL tap) and MIXER (ARP tap): the bank the knobs move --- */
static void draw_faders(uint32_t now, int mix)
{
    struct vs_state *s = vs_state();
    int bank = ui.track & ~3;
    char head[32], n[4];
    scopy(head, mix ? "MIXER  K1-K4: TRACKS " : "BASS  K1-K4: TRACKS ", sizeof head);
    sint(n, bank + 1, 1); scat(head, n, sizeof head); scat(head, "-", sizeof head);
    sint(n, bank + 4, 1); scat(head, n, sizeof head);
    top(head, now);
    for (int i = 0; i < 4; ++i) {
        int t = bank + i, y = 18 + i * 51, sel = t == ui.track;
        int v = mix ? s->param[t][VS_LEVEL] : s->bass[t];
        uint8_t c = sel ? BG : INK;
        if (sel) vs_gfx_rect(0, y, VS_W, 49, INK);
        sint(n, i + 1, 1);
        vs_gfx_text_bold(4, y + 5, n, c, 2);
        vs_gfx_text_bold(24, y + 5, vs_track_name((unsigned)t), c, 2);
        char b[8];
        if (mix) vs_param_format((unsigned)t, VS_LEVEL, b);
        else {   /* low-shelf gain 1 + v^2/5376, shown in whole dB */
            static const uint16_t db[13] = { 100, 112, 126, 141, 158, 178, 200, 224, 251, 282, 316, 355, 398 };
            int g = 100 + v * v * 100 / 5376, d = 0;
            while (d < 12 && g >= (db[d] + db[d + 1]) / 2) ++d;
            b[0] = '+'; sint(b + 1, d, 1);
        }
        bold_right(VS_W - 4, y + 5, b, c, 2);
        bar(24, y + 28, VS_W - 28, 9, v, 127, c);
        if (mix) {                                          /* a hairline that jumps with the track */
            int a = (int)vs_track_activity((unsigned)t) * (VS_W - 28) / 255;
            if (a) vs_gfx_rect(24, y + 41, a, 2, c);
        }
        if (!sel) dotted(0, y + 50, VS_W);
    }
    bottom(now, "TRACK: NEXT BANK");
}

/* --- SENDS (LFO tap): one track and where it goes --- */
static void draw_sends(uint32_t now)
{
    struct vs_state *s = vs_state();
    int t = ui.track, on = s->fx_on >> t & 1;
    top("SENDS  KEY 1-8: FX ON/OFF", now);
    vs_gfx_text_bold(4, 24, vs_track_name((unsigned)t), INK, 4);
    const char *tag = on ? "FX ON" : "FX OFF";
    chip(VS_W - 4 - (vs_gfx_text_bold_width(tag, 2) + 6), 28, tag, on, 2);
    dotted(0, 60, VS_W);
    for (int e = 0; e < 3; ++e) {
        int y = 70 + e * 48, v = s->param[t][VS_CHO + e];
        char b[8]; vs_value_format((unsigned)t, (unsigned)(VS_CHO + e), v, b);
        vs_gfx_text_bold(4, y, vs_param_name((unsigned)(VS_CHO + e)), INK, 2);
        bold_right(VS_W - 4, y, b, INK, 2);
        if (on) bar(4, y + 22, VS_W - 8, 10, v, 127, INK);
        else {                                    /* set, but not reaching the FX: a thin line */
            frame2(4, y + 22, VS_W - 8, 10, INK);
            vs_gfx_rect(6, y + 26, (VS_W - 12) * v / 127, 2, INK);
        }
    }
    bottom(now, "K1-K3: SEND LEVEL  K4: TRACK");
}

/* --- FILES: one slot per row --- */
static void draw_files(uint32_t now)
{
    struct vs_state *s = vs_state();
    static int file_top;
    if (!ui.slots_known) files_refresh();
    char head[40], nm[VS_NAME_LEN + 1];
    for (int i = 0; i < VS_NAME_LEN; ++i) nm[i] = s->name[i];
    nm[VS_NAME_LEN] = 0;
    scopy(head, "FILES   NAME: ", sizeof head);
    int nx = 4 + vs_gfx_text_bold_width(head, 1) + 1;
    scat(head, nm, sizeof head);
    top(head, now);
    if ((now / 250u) & 1u) vs_gfx_rect(nx + ui.name_pos * 7, 13, 6, 1, INK);
    const int rows = 6, rh = 29, ly = 19;
    if (ui.file_cur < file_top) file_top = ui.file_cur;
    if (ui.file_cur >= file_top + rows) file_top = ui.file_cur - rows + 1;
    for (int r = 0; r < rows; ++r) {
        int i = file_top + r, y = ly + r * rh, sel = i == ui.file_cur;
        uint8_t c = sel ? BG : INK;
        if (sel) vs_gfx_rect(0, y, VS_W, rh - 2, INK);
        char n[4]; sint(n, i + 1, 2);
        vs_gfx_text_bold(4, y + 6, n, c, 2);
        vs_gfx_text_bold(40, y + 6, ui.slot_used[i] ? ui.slot_name[i] : "- - -", c, 2);
        if (i == s->slot) vs_gfx_rect(VS_W - 14, y + 10, 6, 6, c);
        if (!sel) dotted(0, y + rh - 2, VS_W);
    }
    static const char *const soft[4] = { "1 LOAD", "2 SAVE", "3 CLEAR", "4 NEW" };
    int x = 4;
    for (int k = 0; k < 4; ++k) {
        int armed = ui.confirm_key == k && (int32_t)(ui.confirm_until - now) > 0;
        x += chip(x, 200, soft[k], armed && ((now / 150u) & 1u), 1) + 4;
    }
    bottom(now, "K1: SLOT  K3/K4: NAME  SAVE: STORE");
}

/* --- SONG (GLO twice) --- */
static void draw_song(uint32_t now)
{
    struct vs_state *s = vs_state();
    unsigned pe, pb; vs_song_status(&pe, &pb);
    top(s->song_on ? (s->song_stop ? "SONG   ON: STOPS" : "SONG   ON: LOOPS") : "SONG   OFF", now);
    const int rows = 6, rh = 30;
    int focus = ui.song_cur;
    if (focus < ui.song_top) ui.song_top = focus;
    if (focus >= ui.song_top + rows) ui.song_top = focus - rows + 1;
    int total = 0;
    for (int i = 0; i < s->song_len; ++i) total += s->song[i].bars;
    for (int r = 0; r < rows; ++r) {
        int i = ui.song_top + r, y = 19 + r * rh;
        if (i >= s->song_len) {
            if (i == 0) { vs_gfx_text_bold(4, y + 8, "EMPTY", INK, 3); vs_gfx_text(4, y + 40, "KEY 1 ADDS THIS PATTERN", INK, 1); }
            break;
        }
        const struct vs_song_step *e = &s->song[i];
        int cur = i == ui.song_cur, play = (unsigned)i == pe;
        uint8_t c = cur ? BG : INK;
        if (cur) vs_gfx_rect(0, y, VS_W, rh - 2, INK);
        char b[16], n[4];
        sint(n, i + 1, 2); vs_gfx_text_bold(4, y + 6, n, c, 2);
        if (i == ui.song_from) vs_gfx_rect(32, y + 6, 3, 16, c);                    /* PLAY starts here */
        scopy(b, "PAT ", sizeof b); sint(n, e->pattern + 1, 2); scat(b, n, sizeof b);
        vs_gfx_text_bold(44, y + 6, b, c, 2);
        scopy(b, "X", sizeof b); sint(n, e->bars, 1); scat(b, n, sizeof b);
        bold_right(VS_W - 4, y + 6, b, c, 2);
        if (play) vs_gfx_rect(44, y + 24, (int)(pb + 1) * (VS_W - 48) / e->bars, 2, c);   /* how far through */
        if (!cur) dotted(0, y + rh - 2, VS_W);
    }
    char b[32], n[8];
    int secs = total * 240 / (s->mparam[VS_M_TEMPO] ? s->mparam[VS_M_TEMPO] : 120);
    sint(n, s->song_len, 1); scopy(b, n, sizeof b); scat(b, s->song_len == 1 ? " ENTRY  " : " ENTRIES  ", sizeof b);
    sint(n, total, 1); scat(b, n, sizeof b); scat(b, " BARS  ", sizeof b);
    sint(n, secs / 60, 1); scat(b, n, sizeof b); scat(b, ":", sizeof b); sint(n, secs % 60, 2); scat(b, n, sizeof b);
    vs_gfx_text_bold(4, 204, b, INK, 1);
    bottom(now, "1 ADD 2 DEL 3 ON/OFF 4 START");
}

/* --- HOME: red on black, the one inverted screen --- */
static void brackets(int x0, int y0, int x1, int y1, int len, uint8_t c)
{
    vs_gfx_rect(x0, y0, len, 2, c); vs_gfx_rect(x0, y0, 2, len, c);
    vs_gfx_rect(x1 - len, y0, len, 2, c); vs_gfx_rect(x1 - 2, y0, 2, len, c);
    vs_gfx_rect(x0, y1 - 2, len, 2, c); vs_gfx_rect(x0, y1 - len, 2, len, c);
    vs_gfx_rect(x1 - len, y1 - 2, len, 2, c); vs_gfx_rect(x1 - 2, y1 - len, 2, len, c);
}
static void title_block(int y, int jitter, uint8_t c)
{
    int w = vs_gfx_text_bold_width("VELVET", 3);
    vs_gfx_text_bold(VS_W / 2 - w / 2 + jitter, y, "VELVET", c, 3);
    vs_gfx_text_bold(VS_W / 2 - w / 2 - jitter, y + 28, "STATIC", c, 3);
}

static void draw_home(uint32_t now)
{
    vs_gfx_clear(INK);
    int kick = (int)vs_track_activity(0), peak = (int)vs_output_peak();
    brackets(20, 34, VS_W - 20, 128, 10, BG);
    int jitter = ui.possessed || (vs_gfx_rand() % 40u) == 0 ? (int)(vs_gfx_rand() % 3u) - 1 : 0;
    title_block(46, jitter, BG);
    vs_gfx_text_center(VS_W / 2, 106, "INDUSTRIAL FM DRUMS", BG, 1);
    /* his eyes: they widen with the kick and weep a thin red line */
    int asleep = !vs_running() && now - ui.stopped_at > 120000u;
    if (vs_state()->current != 12) {                                 /* pattern 13: turned away */
        for (int e = 0; e < 2; ++e) {
            int ex = e ? 138 : 86, ey = 146;
            if (asleep || (now % 5200u) < 130u) { vs_gfx_rect(ex, ey + 3, 16, 2, BG); continue; }
            int g = kick > 150 ? 1 + kick / 100 : 0;
            vs_gfx_rect(ex - g, ey - g, 16 + 2 * g, 7 + 2 * g, BG);
            vs_gfx_rect(ex + 6, ey + 2, 4, 3, INK);
            int len = 22, drop = (int)((now / 45u + (unsigned)e * 7u) % (unsigned)len);
            vs_gfx_rect(ex + 7, ey + 7 + g, 2, len, BG);
            vs_gfx_rect(ex + 7, ey + 7 + g + drop, 2, 3, INK);         /* a drop sliding down */
        }
    }
    int lw = 40 + peak * 160 / 255;                                  /* a line that breathes with the output */
    vs_gfx_rect(VS_W / 2 - lw / 2, 184, lw, 2, BG);
    mm_words(0, 194, 11, 3, 0, BG, now);
    vs_gfx_hline(0, 227, VS_W, BG);
    vs_gfx_text_center(VS_W / 2, 230, "HOME: BACK TO THE GRID", BG, 1);
    vs_crt_state.shake = kick > 220 ? (int)(vs_gfx_rand() % 3u) - 1 : 0;
}

/* --- Boot: the title, then it burns away (two colors: no glow, just char) --- */
static void draw_boot(uint32_t now)
{
    uint32_t t = now - ui.boot_start;
    vs_gfx_clear(INK);
    int burn = t > 1700u;
    uint32_t bt = burn ? t - 1700u : 0;
    if (bt < 1400u) {
        int open = t < 300u ? (int)t * 100 / 300 : 100;           /* brackets close in on the title */
        int dx = (100 - open) * 30 / 100;
        brackets(28 - dx, 76 - dx, VS_W - 28 + dx, 160 + dx, 12, BG);
        title_block(86, (vs_gfx_rand() % (burn ? 3u : 9u) == 0) ? (int)(vs_gfx_rand() % 5u) - 2 : 0, BG);
        if (!burn) vs_gfx_text_center(VS_W / 2, 146, "INDUSTRIAL FM DRUMS", BG, 1);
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
                for (int x = 0; x < FIRE_W; ++x)
                    if (vs_fb[(y * FIRE_S + 1) * VS_W + x * FIRE_S + 1] == BG && (vs_gfx_rand() & 255u) < chance)
                        fire[y * FIRE_W + x] = 15;
            for (int x = 0; x < FIRE_W; ++x) fire[(FIRE_H - 1) * FIRE_W + x] = (uint8_t)(bt > 300u ? 15 : bt / 20u);
        } else if (burn) {
            for (int x = 0; x < FIRE_W; ++x)
                if (fire[(FIRE_H - 1) * FIRE_W + x]) --fire[(FIRE_H - 1) * FIRE_W + x];
        }
        fire_step();
    }
    for (int y = 0; y < FIRE_H; ++y)                               /* hot: solid; warm: a checker */
        for (int x = 0; x < FIRE_W; ++x) {
            int h = fire[y * FIRE_W + x];
            if (h >= 9 || (h >= 5 && ((x + y) & 1))) vs_gfx_rect(x * FIRE_S, y * FIRE_S, FIRE_S, FIRE_S, BG);
        }
    if (t > 3300u) {
        vs_gfx_rect(0, 196, VS_W, 14, INK);
        vs_gfx_text_center(VS_W / 2, 199, "ALL GRIDS LEAD BACK HERE", BG, 1);
    }
}

void vs_ui_draw(uint32_t now)
{
    ++ui.frame;
    if (ui.boot_start == 0xffffffffu) ui.boot_start = now;
    vs_crt_state.roll_y = -100;
    vs_crt_state.flicker = 0;
    vs_crt_state.invert = (int32_t)(ui.seam_until - now) > 0 && ((now / 90u) % 3u) != 0;
    vs_crt_state.shake = 0;
    int run = vs_running();
    if (ui.was_running && !run) ui.stopped_at = now;
    if (!ui.stopped_at) ui.stopped_at = now;
    ui.was_running = run;
    if (run) ui.ever_played = 1;
    if (ui.view == VIEW_BOOT) { draw_boot(now); return; }
    vs_gfx_clear(BG);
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
