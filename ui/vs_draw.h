/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * CUdGEL screens: every page is drawn here, included by vs_ui.c.
 * Only drawing lives here: the panel logic, pages and controls are in vs_ui.c.
 *
 * Two colors, flat: black type on red. Each screen shows one thing: the
 * grid shows only the selected track, a sound page one category of four
 * parameters, the mixer a cudgel a track. Flourishes: the Magic
 * Maker's lines typing out under the grid and the parameters, his figure on
 * HOME, the burning boot title, the transport eye, track names that flare on
 * a hit, Possession's shake and the seam. */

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

/* Battery ADC readings for an empty and a full cell (a guess until it is
 * measured: about 3.5 V and 4.15 V through a 1:2 divider on a 3.3 V ADC).
 * The GLOBAL page shows the live reading. */
#define VS_BAT_EMPTY 540
#define VS_BAT_FULL  645
/* A black banner, rotting a little: static specks and a row or two shoved
 * sideways now and then, as on CORRUPT (which shoves harder). */
static void glitch_rows(int y0, int y1, int n, int amp);
static void banner_rot(int y0, int y1, int x1)
{
    for (int i = 0; i < 24; ++i) vs_gfx_pixel((int)(vs_gfx_rand() % (unsigned)x1), y0 + (int)(vs_gfx_rand() % (unsigned)(y1 - y0)), BG);
    if ((vs_gfx_rand() & 3u) == 0) glitch_rows(y0, y1, 1, 3);
}
/* Header: small heavy type on the left, the eye and the tempo on the right. */
static void top(const char *left, uint32_t now)
{
    vs_gfx_text_bold(4, 4, left, INK, 1);
    char b[8]; sint(b, vs_state()->mparam[VS_M_TEMPO], 1);
    int w = vs_gfx_text_bold_width(b, 1);
    vs_gfx_text_bold(VS_W - 4 - w, 4, b, INK, 1);
    int ex = VS_W - 4 - w - 10, ey = 7;          /* the eye: open and blinking while running */
    if (ui.bat16) {                              /* the battery: four bars, the last one blinks when low */
        int lv = (ui.bat16 / 16 - VS_BAT_EMPTY) * 4 / (VS_BAT_FULL - VS_BAT_EMPTY) + 1;
        lv = lv < 0 ? 0 : (lv > 4 ? 4 : lv);
        int bx = ex - 5 - 23;
        vs_gfx_frame(bx, 3, 17, 9, INK); vs_gfx_rect(bx + 17, 5, 2, 5, INK);
        if (lv > 1 || (now / 400) & 1)
            for (int i = 0; i < (lv ? lv : 1); ++i) vs_gfx_rect(bx + 2 + i * 4, 5, 3, 5, INK);
    }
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
    if (ui.keys) { vs_gfx_rect(x0, 225, 34, 15, INK); vs_gfx_text_bold(x0 + 3, 229, "KEYS", BG, 1); x0 += 36; }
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

/* --- hits: a flash on every trigger, read from the engine's hit counter,
 * so quiet tracks flash too and long kicks don't stay lit --- */
static uint8_t hit_seen[VS_TRACKS]; static uint32_t hit_at[VS_TRACKS];
static void hits_update(uint32_t now)
{
    for (unsigned t = 0; t < VS_TRACKS; ++t) {
        uint8_t h = (uint8_t)vs_track_hits(t);
        if (h != hit_seen[t]) { hit_seen[t] = h; hit_at[t] = now; }
    }
}
static int hit_flash(int t, uint32_t now) { return hit_at[t] && now - hit_at[t] < 90u; }

struct row { const char *name; char value[12]; int v, max, locked; };

/* --- the live icon beside a sound page's band: what its four knobs
 * are doing, redrawn every frame from the values shown (locks included).
 * DIRT plots the engine's own shaper; every other page runs a tiny
 * picture voice (an envelope, two oscillators, noise, echoes, a crusher)
 * set up from its four values. --- */
enum { IK_BODY, IK_SHAPE, IK_FM, IK_NOISE, IK_HIT, IK_DIRT, IK_GRIT, IK_SEND, IK_OUT,
       IK_SHELL, IK_HAMMER, NIK };
static int icon_wave(int p)                     /* a sine, near enough: one turn = 256, out +-100 */
{
    int x = p & 127, y = x * (128 - x) / 41;
    return p & 128 ? -y : y;
}
/* The picture voice's settings, and what each page's knobs set them to: a
 * table rather than code, which keeps the whole thing in a few hundred bytes. */
enum { P_AMP, P_F, P_F2, P_M2, P_SW, P_SWD, P_DEC, P_HOLD, P_RELAT, P_REL,
       P_IDX, P_RAT, P_FDEC, P_FB, P_NZ, P_NZT, P_SM, P_BITS, P_SH, P_MIX, P_ECHO,
       P_EFB, P_CLICK, P_AJIT, NP };
static const int16_t icon_def[NP] = { 100, 192, 96, 0, 0, 256, 250, 0, 64, 256,
                                      0, 16, 256, 0, 0, 0, 256, 0, 1, 128, 0, 256, 0, 0 };
/* one setting: knob (K1-K4, or 4: none) times mul, shifted, plus add (bit 3 of
 * sh: add to what an earlier entry set; bit 4: add is doubled) */
struct icon_op { uint8_t dk, mul, sh, add; };
#define IO(dst, k, mul, sh, add) { (uint8_t)((dst) | (k) << 5), (uint8_t)(int8_t)(mul), (uint8_t)((sh) | ((add) > 255 ? 16 : 0)), (uint8_t)((add) > 255 ? (add) / 2 : (add)) }
#define IC(dst, v) IO(dst, 4, 0, 0, v)
#define IDK(dst, k) IO(dst, k, 40, 7, 216)     /* a decay knob, as a per-point multiplier (Q8) */
static const struct icon_op icon_ops[] = {
    /* BODY   */ IO(P_F, 0, 4, 0, 64), IDK(P_DEC, 1), IO(P_SW, 2, 8, 0, 0), IDK(P_SWD, 3),
    /* SHAPE  */ IO(P_HOLD, 0, 1, 2, 0), IO(P_M2, 1, 1, 0, 0), IO(P_CLICK, 2, 1, 0, 0), IO(P_IDX, 3, 1, 0, 0), IC(P_RAT, 48), IC(P_DEC, 248),
    /* FM     */ IC(P_F, 128), IO(P_RAT, 0, 45, 5, 4), IO(P_IDX, 1, 2, 0, 0), IDK(P_FDEC, 2), IO(P_FB, 3, 1, 0, 0), IC(P_DEC, 252),
    /* NOISE  */ IO(P_AMP, 0, 100, 7, 0), IC(P_NZ, 128), IO(P_NZT, 1, 3, 7, 0), IDK(P_DEC, 2), IO(P_SM, 3, 15, 3, 16),
    /* HIT    */ IC(P_F, 160), IC(P_ECHO, 32), IO(P_EFB, 2, 1, 0, 256), IC(P_AMP, 64), IO(P_AJIT, 3, 42, 7, 1), IO(P_CLICK, 0, 3, 2, 0), IO(P_HOLD, 1, 10, 7, 0), IC(P_DEC, 226),
    /* DIRT   */
    /* GRIT   */ IC(P_F, 64), IC(P_DEC, 256), IO(P_BITS, 0, 5, 4, 0), IO(P_SH, 1, 1, 3, 1), IO(P_SM, 2, 7, 2, 32), IO(P_MIX, 3, 1, 0, 1),
    /* SEND   */ IC(P_F, 256), IO(P_DEC, 2, 1, 2, 220), IC(P_CLICK, 100), IC(P_ECHO, 16), IO(P_EFB, 1, 2, 0, 0), IO(P_NZ, 2, 1, 0, 0), IO(P_IDX, 0, 1, 1, 0), IC(P_RAT, 2),
    /* OUT    */ IO(P_AMP, 0, 100, 7, 0), IO(P_RELAT, 3, 1, 1, 4), IC(P_REL, 120),
    /* SHELL  */ IC(P_F, 96), IO(P_F2, 0, 4, 0, 130), IO(P_F2, 1, 1, 0 | 8, 0), IC(P_M2, 60), IO(P_SM, 2, -7, 2, 256), IO(P_IDX, 3, 1, 1, 0),
    /* HAMMER */ IO(P_F, 0, 3, 0, 32), IO(P_AMP, 1, 90, 7, 10), IDK(P_DEC, 2), IO(P_CLICK, 3, 100, 7, 0),
};
/* where each page's entries start, in IK_ order, and the end */
static const uint8_t icon_op0[] = { 0, 4, 10, 16, 21, 29, 29, 35, 43, 46, 52, 56 };
_Static_assert(sizeof icon_ops / sizeof icon_ops[0] == 56 && sizeof icon_op0 == NIK + 1, "icon_op0 out of step with icon_ops");

static void icon_pts(int k, const struct row *r, uint32_t now, int8_t *o)
{
    int P[NP];
    for (int i = 0; i < NP; ++i) P[i] = icon_def[i];
    for (int j = icon_op0[k]; j < icon_op0[k + 1]; ++j) {
        const struct icon_op *op = &icon_ops[j];
        int src = op->dk >> 5, v = (src < 4 ? r[src].v * (int8_t)op->mul >> (op->sh & 7) : 0) + (op->add << (op->sh >> 4));
        P[op->dk & 31] = (op->sh & 8 ? P[op->dk & 31] : 0) + v;
    }
    if (P[P_RELAT] < 5) P[P_RELAT] = 64;        /* OUT's GATE at 0: no gate */
    int amp = P[P_AMP] - (int)(P[P_AJIT] ? vs_gfx_rand() % (unsigned)P[P_AJIT] : 0u),
        f = P[P_F], bits = P[P_NZT] == 1 ? 40 : P[P_BITS], echo = P[P_ECHO];
    int e = 256, ie = 256, se = 256, p1 = (int)(now / 4u), p2 = 0, pm = 0, prev = 0, lp = 0, hx = 0, g = 256, t0 = 0;
    uint32_t rng = 0x2545f491u + (now / 120u) * 2654435761u;
    for (int i = 0; i < 64; ++i) {
        if (echo && i && i % echo == 0) { g = g * P[P_EFB] >> 8; e = 256; t0 = i; }
        if (i >= P[P_RELAT]) e = e * P[P_REL] >> 8;
        else if (i >= P[P_HOLD] + t0) e = e * P[P_DEC] >> 8;
        int m = P[P_IDX] * ie >> 8; ie = ie * P[P_FDEC] >> 8;
        pm += f * P[P_RAT] >> 4; p1 += f + (P[P_SW] * se >> 8); se = se * P[P_SWD] >> 8; p2 += P[P_F2];
        int x = icon_wave((p1 >> 4) + m * icon_wave((pm >> 4) + (P[P_FB] * prev >> 7)) / 100);
        if (P[P_M2]) x = (x * (128 - P[P_M2]) + icon_wave(p2 >> 4) * P[P_M2]) >> 7;
        rng = rng * 1103515245u + 12345u;
        if (P[P_NZ]) { int n = ((int)(rng >> 24) - 128) * 25 / 32; x = P[P_NZT] == 2 ? x * n / 100 : (x * (128 - P[P_NZ]) + n * P[P_NZ]) >> 7; }
        int cl = x;
        if (i % P[P_SH] == 0) hx = x;
        x = bits > 1 ? hx / bits * bits : hx;
        x = cl + ((x - cl) * P[P_MIX] >> 7);
        lp += (x - lp) * P[P_SM] >> 8; x = lp; prev = x;
        int y = (x * e >> 8) * g >> 8;
        y = y * amp / 100 + (i == t0 ? P[P_CLICK] * g >> 8 : 0);
        o[i] = (int8_t)(y < -100 ? -100 : y > 100 ? 100 : y);
    }
}
static void icon_box(int k, const struct row *r, uint32_t now, int x0, int y0, int w, int h)
{
    frame2(x0, y0, w, h, INK);
    int8_t pts[64];
    if (k == IK_DIRT) { vs_curve_request(ui.track); (void)vs_curve_read(pts); }
    else icon_pts(k, r, now, pts);
    int mid = y0 + h / 2, lx = -1, ly = 0;
    for (int i = 0; i < 64; ++i) {
        int x = x0 + 4 + i * (w - 9) / 63;
        int y = mid - pts[i] * (h / 2 - 5) / 100;
        if (lx >= 0) { vs_gfx_line(lx, ly, x, y, INK); vs_gfx_line(lx, ly + 1, x, y + 1, INK); }
        lx = x; ly = y;
    }
    if (k == IK_OUT) vs_gfx_rect(x0 + 3 + r[1].v * (w - 9) / 127, y0 + h - 4, 3, 2, INK);   /* PAN */
}
static void knob_card(uint32_t now);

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
    int hit = !muted && hit_flash(t, now);
    if (hit) vs_gfx_rect(0, 18, 146, 40, INK);
    sint(n, t + 1, 1);
    vs_gfx_text_bold(4, 24, n, hit ? BG : INK, 4);
    vs_gfx_text_bold(36, 24, vs_track_name((unsigned)t), hit ? BG : INK, 4);
    if (hit) banner_rot(18, 58, 146);
    if (ui.solo >> t & 1u) chip(VS_W - 4 - vs_gfx_text_bold_width("SOLO", 2) - 6, 26, "SOLO", 1, 2);
    else if (muted) chip(VS_W - 4 - vs_gfx_text_bold_width("MUTED", 2) - 6, 26, "MUTED", 1, 2);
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
        if (ui.hold_key >= 0 && ui.hold_track == t && ui.hold_step == st) {                       /* the held step */
            vs_gfx_frame(x - 3, y - 3, cw + 6, ch + 6, INK); vs_gfx_frame(x - 2, y - 2, cw + 4, ch + 4, INK);
            vs_gfx_rect(x, y, cw, ch, BG); vs_gfx_rect(x + 3, y + 3, cw - 6, ch - 6, INK);
        }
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
    knob_card(now);
    {   /* EDIT, ARP or a step held: what it does with the others */
        const char *l1 = 0, *l2 = 0;
        if (ui.prev_buttons >> VS_B_EDIT & 1u) { l1 = "EDIT+ SAVE: NEW  OCT-: CLEAR  GLO: LINK"; l2 = "SEQ: CLEAR ALL  OCT+: COPY  BLACK: MUTE"; }
        else if (ui.prev_buttons >> VS_B_ARP & 1u) { l1 = "ARP +  STEP: RATCHET"; l2 = "BLACK KEY: SOLO (AGAIN: UNSOLO)"; }
        else if (ui.hold_key >= 0) { l1 = "TAP OTHER STEPS: PASTE THIS ONE"; l2 = "KNOBS: LOCK  K4: NOTE"; }
        if (l1) {
            vs_gfx_rect(0, 196, VS_W, 28, INK);
            vs_gfx_text_center(VS_W / 2, 200, l1, BG, 1);
            vs_gfx_text_center(VS_W / 2, 212, l2, BG, 1);
        }
    }
    bottom(now, ui.live ? "THE GRID FOLLOWS THE PLAYHEAD" : "K1 DRV K2 TYP K3 DEC K4 TUNE  HOLD EDIT");
}

/* --- PUNCH: a lane of SWARM, RELAPSE and RUPTURE under the pattern, one bar long --- */
static void draw_punch(uint32_t now)
{
    static const char *const names[3] = { "SWARM", "RELAPSE", "RUPTURE" };
    struct vs_state *s = vs_state();
    unsigned lane = vs_lane_now(), at = lane >> 4;
    char b[28], n[4];
    scopy(b, "PAT ", sizeof b); sint(n, s->current + 1, 2); scat(b, n, sizeof b); scat(b, "   PUNCH-IN LANE", sizeof b);
    top(b, now);
    for (int r = 0; r < 3; ++r) {
        int y = 24 + r * 64;
        chip(4, y, names[r], r == ui.punch_row, 2);
        for (int i = 0; i < 16; ++i) {
            int x = 5 + i * 14 + (i >> 2) * 2;
            if (s->punch[s->current][r * 2 + (i >> 3)] >> (i & 7) & 1u) vs_gfx_rect(x, y + 26, 12, 22, INK);
            else frame2(x, y + 26, 12, 22, INK);
            if (lane && (int)at == i) vs_gfx_rect(x, y + 51, 12, 3, INK);   /* the playhead */
        }
    }
    bottom(now, "PUNCH KEY: ROW  KEYS: STEPS");
}

/* The footer when there is nothing to tell: the Magic Maker's line,
 * crawling past like a ticker. */
static void bottom_mm(uint32_t now, int hint_k)
{
    (void)hint_k;
    if (ui.live || ui.keys || ((int32_t)(ui.notice_until - now) > 0 && ui.notice[0])) { bottom(now, ui.keys ? "REC + PLAY: RECORD  LFO: ACCENT" : ""); return; }
    int speaking;
    const char *say = usher_say(now, &speaking);
    if (say == his_talk()) { bottom(now, say); return; }         /* talking: each line stands still */
    char line[80]; int n = 0;
    for (const char *p = say; *p && n < 78; ++p) line[n++] = *p == '\n' ? ' ' : *p;
    line[n] = 0;
    vs_gfx_rect(0, 224, VS_W, 16, BG);
    vs_gfx_hline(0, 224, VS_W, INK);
    int w = vs_gfx_text_width(line, 1) + 60;
    int x = VS_W - (int)((now / 25u) % (unsigned)(w + VS_W));
    vs_gfx_text(x, 229, line, INK, 1);
}

/* The Magic Maker's crying eyes, at the right end of a black banner from y0
 * to y1: they look about (aside, at her, while IKLwA's character talks),
 * shake when shaken, and their tears stay inside. */
static void eye(int cx, int cy, int hw, int open, int look, int side);
static void banner_eyes(int x0, int y0, int y1, int shake, uint32_t now)
{
    for (int e = -1; e <= 1; e += 2) {
        const int cx = x0 + 22 + e * 12 + (shake ? (int)(vs_gfx_rand() % 3u) - 1 : 0), cy = y0 + 11, room = y1 - cy - 5;
        eye(cx, cy, 10, (now % 4700u) < 120u ? 0 : 6, talk_turn() == 2 ? 5 : (int)(now / 900u % 5u) - 2, e);
        const int pos = (int)((now / 60u + (unsigned)(e + 1) * 4u) % (unsigned)(room - 3));
        vs_gfx_rect(cx, cy + 5, 2, room, BG); vs_gfx_rect(cx - 1, cy + 5 + pos, 4, 3, BG);
    }
}

/* --- the category pages: sound, LFO and GLOBAL ---
 * One category at a time, named big; only its four parameters, one row per
 * knob (K1-K4 turn them directly); the row turned last is inverted. ENV
 * and OCT+ step to the next category, OCT- back. */

static void category(const char *head, const char *group, int gi, int gn, const struct row *r, int icon, uint32_t now)
{
    top(head, now);
    int bw = icon >= 0 ? 184 : VS_W;                     /* the category, as a solid band */
    vs_gfx_rect(0, 18, bw, 30, INK);
    /* where it sits among the categories, as 4/9 beside the eyes; the name
     * drops to the smaller size when it would reach the number */
    int room = bw - 60;
    if (gn > 1) {
        char n[8], m[4];
        sint(n, gi + 1, 1); scat(n, "/", sizeof n); sint(m, gn, 1); scat(n, m, sizeof n);
        bold_right(bw - 52, 27, n, BG, 1);
        room = bw - 88;
    }
    int big = vs_gfx_text_bold_width(group, 3) <= room;
    vs_gfx_text_bold(6, big ? 22 : 26, group, BG, big ? 3 : 2);
    banner_eyes(bw - 48, 18, 48, 0, now);
    banner_rot(18, 48, bw);
    if (icon >= 0) icon_box(icon, r, now, 190, 18, 46, 30);
    vs_gfx_text(4, 52, gn > 1 ? (ui.view == VIEW_LFO ? "LFO/OCT: OTHER LFO" : "ENV/OCT: NEXT GROUP") : "", INK, 1);
    bold_right(VS_W - 4, 52, "K1-K4 TURN", INK, 1);
    for (int k = 0; k < 4; ++k) {
        int y = 63 + k * 40, on = ui.knob_focus == k;
        uint8_t fg = on ? BG : INK;
        if (on) vs_gfx_rect(0, y - 1, VS_W, 39, INK);
        else if (k) dotted(0, y - 2, VS_W);
        char kn[3] = { 'K', (char)('1' + k), 0 };
        vs_gfx_text(4, y + 5, kn, fg, 1);
        int nx = vs_gfx_text_bold(20, y + 2, r[k].name, fg, 2) + 6;
        if (r[k].locked) nx += chip(nx, y + 2, r[k].locked == 1 ? "LOCK" : "HELD", r[k].locked == 1, 1) + 4;
        int sc = vs_gfx_text_bold_width(r[k].value, 3) <= VS_W - 4 - nx ? 3 : 2;
        bold_right(VS_W - 4, y + (sc == 3 ? 0 : 2), r[k].value, fg, sc);
        bar(20, y + 27, VS_W - 24, 6, r[k].v, r[k].max, fg);
    }
    bottom_mm(now, 0);
}

static void draw_sound(uint32_t now)
{
    struct vs_state *s = vs_state();
    const char *group = vs_sound_page((unsigned)ui.track, (unsigned)ui.sound_page);
    char head[24]; scopy(head, vs_track_name((unsigned)ui.track), sizeof head);
    scat(head, VS_IS_METAL(ui.track) ? "  METAL" : "  SOUND", sizeof head);
    if (!group) group = sound_pages[ui.sound_page];
    struct row r[4];
    for (int k = 0; k < 4; ++k) {
        int p = ui.sound_page * 4 + k, val = s->param[ui.track][p];
        r[k].locked = 0;
        if (ui.hold_key >= 0 && ui.hold_track == ui.track) {
            int lv = vs_lock_get(s->current, (unsigned)ui.hold_step, (unsigned)ui.track, (unsigned)p);
            if (lv >= 0) { val = lv; r[k].locked = 1; } else r[k].locked = 2;   /* held: turning locks it */
        }
        r[k].name = vs_param_label((unsigned)ui.track, (unsigned)p);
        vs_value_format((unsigned)ui.track, (unsigned)p, val, r[k].value);
        r[k].v = val; r[k].max = 127;
    }
    category(head, group, ui.sound_page, N_SOUND, r,
             VS_IS_METAL(ui.track) && (ui.sound_page == 1 || ui.sound_page == 2) ? IK_SHELL - 1 + ui.sound_page : ui.sound_page, now);
}

/* --- the effects, as in IKLwA: a live picture across the page, and the four
 * knobs under it --- */
static int root(int v) { int r = 0; for (int b = 128; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }
static int bay(int x, int y) { static const uint8_t b[16] = { 0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5 }; return b[(y & 3) * 4 + (x & 3)]; }
static void column(int x, int mid, int up, int down, int shade)   /* a bar about mid, its ends dithered */
{
    for (int y = mid - up; y <= mid + down; ++y) if (shade > bay(x, y)) vs_gfx_pixel(x, y, INK);
}
static void thick(int x0, int y0, int x1, int y1, uint8_t c)
{
    vs_gfx_line(x0, y0, x1, y1, c); vs_gfx_line(x0 + 1, y0, x1 + 1, y1, c); vs_gfx_line(x0, y0 + 1, x1, y1 + 1, c);
}
/* CHORUS: its voices, as far apart as WIDTH, as heavy as RETURN */
static void pic_chorus(const int *v, uint32_t now)
{
    for (int k = 0; k < 3; ++k)
        for (int x = 0, ly = 0; x < 224; ++x) {
            int y = 85 + (k - 1) * v[2] / 9 + (vs_gfx_isin(x * 2 + k * 85 + (int)(now * (unsigned)(v[0] + 8) / 1400u)) * v[1] / 8 + vs_gfx_isin(x * 5 + k * 40) * 3) / 127;
            for (int i = 0; x && i <= v[3] / 32; ++i) vs_gfx_line(7 + x, ly + i, 8 + x, y + i, INK);
            ly = y;
        }
}
/* DELAY: what is in the delay line now, running left to right, one side up and
 * the other down. The posts are where the echoes fall: TIME apart, as tall as
 * FDBK leaves them, thinner as TONE darkens them, torn by DIRT. */
static void pic_delay(const int *v)
{
    static const uint8_t x12[12] = { 6, 8, 12, 16, 18, 24, 32, 36, 48, 64, 72, 96 };   /* as div_x12 in the engine */
    int gap = x12[(v[0] * 12) >> 7] * 383 / (vs_state()->mparam[VS_M_TEMPO] | 1);
    for (int x = 0; x < 224; ++x) {
        int l = (int)vs_delay_view(0, (unsigned)x * 18u) / 2, r = (int)vs_delay_view(1, (unsigned)x * 18u) / 2;
        column(8 + x, 86, l > 28 ? 28 : l, r > 28 ? 28 : r, 16);
    }
    if (gap > 224) gap = 224;
    if (gap < 4) gap = 4;
    for (int x = 0, h = 28 * 256, sh = 16 * 256; x < 224 && h > 256; x += gap) {
        for (int i = 0; i < 3; ++i) { int t = h / 256 - (int)(vs_gfx_rand() % (unsigned)(1 + v[3] / 12)); if (t > 0) column(8 + x + i, 86, t, t, sh / 256 + 1); }
        h = h * v[1] / 130; sh = sh * (v[2] + 128) / 256;
    }
}
/* REVERB: a hall, as deep as SIZE. What rings in it now runs away down the
 * walls, fading sooner with DAMP. GATE's teeth close on it. */
static void pic_reverb(const int *v)
{
    static uint8_t past[32]; static uint32_t at;
    uint8_t shade[31];
    int deep = 24 + v[0], ring = -1, last = -9;
    past[++at & 31u] = (uint8_t)root((int)vs_reverb_view() * 256);
    for (int k = 0; k <= 30; ++k) {                        /* k: pixels in from the edge */
        int z = k < 30 ? 480 / (30 - k) - 16 : deep, w = z >= deep ? 99 : z / 16;
        if (z > deep) z = deep;                            /* the end wall is flat */
        int line = w != ring && k > last + 2;
        if (line) last = k;
        shade[k] = (uint8_t)(line ? 16 : past[(at - (unsigned)z / 5u) & 31u] * (150 - v[1] * z / deep) / 3600);
        ring = w;
    }
    int bite = v[2] ? 18 - v[2] / 9 : 0;
    for (int y = 56; y <= 116; ++y)
        for (int x = 8; x < 232; ++x) {
            int dx = x < 120 ? 119 - x : x - 120, ky = y < 86 ? y - 56 : 116 - y, kx = 30 - (dx * 69 >> 8), t = (x & 15) - 8;
            int tooth = bite * (8 - (t < 0 ? -t : t)) / 8 - ky;
            if (tooth > 0 || ((!bite || tooth < -2) && shade[kx < ky ? kx : ky] > bay(x, y))) vs_gfx_pixel(x, y, INK);
        }
    for (int i = 0; i < 4; ++i) {                          /* the corners */
        int sx = i & 1 ? -1 : 1, sy = i & 2 ? -1 : 1, e = 480 / (deep + 16);
        thick(119 - sx * 111, 86 - sy * 30, 119 - sx * e * 111 / 30, 86 - sy * e, INK);
    }
}
/* M.DIRT: the curve everything goes through, and a wave pushed through it,
 * as loud as the mix is now; the clean one is dotted */
static void pic_dirt(uint32_t now)
{
    int8_t c[64]; vs_curve_request(-1); (void)vs_curve_read(c);
    int a = 40 + (int)vs_output_peak() / 3, ly = 0, sum = c[31] + c[32];
    frame2(8, 56, 60, 61, INK);
    for (int x = 0; x < 214; ++x) {
        int in = x < 56 ? (x - 28) * 127 / 28 : vs_gfx_isin((x - 56) * 4 + (int)(now / 12u)) * a / 127, i = 32 + in / 4;
        int y = 86 - (c[i < 0 ? 0 : i > 63 ? 63 : i] - sum / 2) * 26 / 120, px = x < 56 ? 10 + x : 18 + x;
        y = y < 58 ? 58 : y > 112 ? 112 : y;
        if (x && x != 56) thick(px - 1, ly, px, y, INK);
        if (x >= 56 && !(x & 3)) vs_gfx_pixel(px, 86 - in * 26 / 120, INK);
        ly = y;
    }
}
/* OUTPUT: how loud it has just been, newest at the right, in BITS' steps, its
 * edge thinned by TONE. The dotted line is OUT. */
static void pic_output(const int *v)
{
    static uint8_t past[56]; static uint32_t at;
    past[++at % 56u] = (uint8_t)vs_output_peak();
    int st = 1 + v[0] / 16;
    for (int k = 0; k < 56; ++k) {
        int h = past[(at + 1u + (unsigned)k) % 56u] * 27 / 255 / st * st;
        for (int x = 0; x < 4 - (v[0] > 0); ++x) { column(8 + k * 4 + x, 86, h, h, 2 + v[1] / 9); column(8 + k * 4 + x, 86, h * 5 / 8, h * 5 / 8, 16); }
    }
    dotted(8, 85 - v[3] * 27 / 127, 224); dotted(8, 87 + v[3] * 27 / 127, 224);
}
/* SHATTER: eight steps of a held track, by the engine's sums: cut to SIZE,
 * coarser with CRUSH, slower with DROP, quieter with FADE */
static void pic_shatter(const int *v, uint32_t now)
{
    int g = 28 * 256, rate = 256, sz = v[0] * 4 >> 7;
    for (int n = 0; n < 8; ++n) {
        int w = 28 >> (sz ? sz - 1 : n < 2 ? 0 : n < 4 ? 1 : 2), a = v[1] * n >> 3, hold = 1 + (a * a >> 11), h = 0;
        for (int x = 0; x < 28; ++x) {
            int i = x % w;
            if (i % hold == 0) h = g / 256 * (32 - i) / 32 * (40 + (vs_gfx_isin(i * rate * 26 / 256) + 127) / 3) / 124;
            if (i) column(8 + n * 28 + x, 86, h, h, 16);
        }
        rate -= rate * v[2] >> 10; g -= g * v[3] >> 9;
    }
    vs_gfx_hline(8, 86, 224, INK);
    if (ui.shatter) glitch_rows(56, 118, 6, 12);
    else if (vs_running()) for (int y = 56; y < 118; ++y)   /* a scan over them, a step at a time */
        for (int x = 0; x < 2; ++x) { uint8_t *p = &vs_fb[y * VS_W + 8 + x + (int)(now / 8u % 222u)]; *p = *p == INK ? BG : INK; }
}

static void draw_fx(uint32_t now)
{
    top("FX", now);
    vs_gfx_rect(0, 18, VS_W, 30, INK);
    vs_gfx_text_bold(6, 22, fx_pages[ui.fx_page], BG, 3);
    char n[8] = { (char)('1' + ui.fx_page), '/', '0' + N_FX, 0 };
    bold_right(VS_W - 54, 27, n, BG, 1);
    banner_eyes(VS_W - 48, 18, 48, 0, now);
    banner_rot(18, 48, VS_W);
    int v[4];
    for (int k = 0; k < 4; ++k) {
        int p = FX_P(k), y = 122 + k * 25, on = ui.knob_focus == k;
        uint8_t c = on ? BG : INK;
        char kn[3] = { 'K', (char)('1' + k), 0 }, val[8];
        v[k] = vs_mparam_get((unsigned)p);
        if (on) vs_gfx_rect(0, y - 1, VS_W, 24, INK); else if (k) dotted(0, y - 2, VS_W);
        vs_gfx_text(4, y + 6, kn, c, 1);
        vs_gfx_text_bold(20, y + 3, vs_mparam_name((unsigned)p), c, 2);
        vs_mparam_format((unsigned)p, val); bold_right(VS_W - 4, y + 3, val, c, 2);
        vs_gfx_hline(20, y + 21, 216, c); vs_gfx_rect(20, y + 20, v[k] * 216 / 127, 3, c);
    }
    switch (ui.fx_page) {
    case 0: pic_chorus(v, now); break;
    case 1: pic_delay(v); break;
    case 2: pic_reverb(v); break;
    case 3: pic_dirt(now); break;
    case 4: pic_output(v); break;
    default: pic_shatter(v, now); break;
    }
    if (ui.fx_page == 0) bottom(now, "FX/OCT: NEXT GROUP"); else if (ui.fx_page == 5) bottom(now, "HOLD FX + A TRACK'S BLACK KEY"); else bottom_mm(now, 0);
}

static void draw_glo(uint32_t now)
{
    struct vs_state *s = vs_state();
    static const char *const n[4] = { "TEMPO", "SWING", "LENGTH", "PATTERN" };
    struct row r[4];
    for (int k = 0; k < 4; ++k) { r[k].name = n[k]; r[k].max = 127; r[k].locked = 0; }
    sint(r[0].value, s->mparam[VS_M_TEMPO], 1); r[0].v = s->mparam[VS_M_TEMPO] - 40; r[0].max = 210;
    vs_mparam_format(VS_M_SWING, r[1].value); r[1].v = s->mparam[VS_M_SWING];
    r[2].v = track_len(ui.track); sint(r[2].value, r[2].v, 1); r[2].max = 64;
    int pv = vs_pattern_pending() != 0xff ? (int)vs_pattern_pending() : s->current;
    sint(r[3].value, pv + 1, 2); r[3].v = pv; r[3].max = 15;
    if (vs_pattern_pending() != 0xff && ((now / 200) & 1)) scopy(r[3].value, "--", sizeof r[3].value);
    char hd[20] = "GLOBAL";                      /* the raw battery reading, for calibrating the icon */
    if (ui.bat16) { char n[6]; scopy(hd, "GLOBAL  BATT ", sizeof hd); sint(n, ui.bat16 / 16, 1); scat(hd, n, sizeof hd); }
    if (ui.link) scopy(hd, ui.link == 2 ? "LINKED" : "LINK: WAITING", sizeof hd);
    category(hd, "GLOBAL", 0, 1, r, -2, now);
}

/* --- CORRUPT (SCL): the selected track, rotting a key at a time --- */
static void glitch_rows(int y0, int y1, int n, int amp)   /* slice and shove a few rows */
{
    for (int k = 0; k < n; ++k) {
        int y = y0 + (int)(vs_gfx_rand() % (unsigned)(y1 - y0)), h = 1 + (int)(vs_gfx_rand() % 4u);
        int dx = (int)(vs_gfx_rand() % (unsigned)(2 * amp + 1)) - amp;
        for (int r = y; r < y + h && r < y1; ++r) {
            uint8_t *row = &vs_fb[r * VS_W], tmp[VS_W];
            for (int x = 0; x < VS_W; ++x) { int sx = x - dx; tmp[x] = row[sx < 0 ? 0 : (sx >= VS_W ? VS_W - 1 : sx)]; }
            for (int x = 0; x < VS_W; ++x) row[x] = tmp[x];
        }
    }
}
static void draw_corrupt(uint32_t now)
{
    struct vs_state *s = vs_state();
    const uint8_t *st = s->pattern[s->current].steps[ui.track];
    int len = track_len(ui.track), fresh = (int)(now - ui.cr_at) < 600 ? 600 - (int)(now - ui.cr_at) : 0;
    int live = ui.cr_key >= 0 && ui.cr_track == ui.track;
    top("CORRUPT", now);
    /* the title: black band, the word in red, static creeping in */
    vs_gfx_rect(0, 18, VS_W, 38, INK);
    vs_gfx_text_bold(8, 23, "CORRUPT", BG, 4);
    for (int i = 0; i < 40 + fresh / 4; ++i) vs_gfx_pixel((int)(vs_gfx_rand() % VS_W), 18 + (int)(vs_gfx_rand() % 38u), BG);
    banner_eyes(190, 20, 56, fresh, now);                    /* his eyes, watching it rot */
    glitch_rows(18, 56, 1 + fresh / 100, 3 + fresh / 60);
    /* the track and how far gone it is */
    int rot = 0, on = 0;
    for (int i = 0; i < len; ++i) { on += st[i] & VS_STEP_ON; if (live && st[i] != ui.cr_undo[i]) ++rot; }
    char b[40], n[4];
    sint(n, ui.track + 1, 1); scopy(b, n, sizeof b); scat(b, " ", sizeof b); scat(b, vs_track_name((unsigned)ui.track), sizeof b);
    vs_gfx_text_bold(4, 60, b, INK, 3);
    /* what just happened, and what the next key does */
    if (live) {
        scopy(b, "KEY ", sizeof b); sint(n, ui.cr_key + 1, 1); scat(b, n, sizeof b);
        scat(b, ": ", sizeof b); sint(n, rot, 1); scat(b, n, sizeof b); scat(b, " STEPS", sizeof b);
        bold_right(VS_W - 4, 60, b, INK, 1);
        scopy(b, "KEY ", sizeof b); sint(n, ui.cr_key + 1, 1); scat(b, n, sizeof b); scat(b, " AGAIN: UNDO", sizeof b);
        bold_right(VS_W - 4, 72, b, INK, 1);
    } else {
        bold_right(VS_W - 4, 60, "PRESS ANY", INK, 1);
        bold_right(VS_W - 4, 72, "WHITE KEY", INK, 1);
    }
    /* the steps: rotten ones in a checker, the playhead under */
    unsigned pos = vs_track_position((unsigned)ui.track);
    int page = (int)pos / 16 * 16;
    for (int i = 0; i < 16; ++i) {
        int x = 6 + (i & 7) * 29, y = 94 + (i >> 3) * 30, k = page + i;
        if (k >= len) { dotted(x, y + 10, 26); continue; }
        int hit = st[k] & VS_STEP_ON, bad = live && st[k] != ui.cr_undo[k];
        if (bad) {
            for (int yy = 0; yy < 22; ++yy) for (int xx = 0; xx < 26; ++xx)
                if (((xx >> 1) + (yy >> 1) + (int)(now / 90u)) & 1) vs_gfx_pixel(x + xx, y + yy, INK);
            if (hit) vs_gfx_rect(x + 7, y + 6, 12, 10, INK);
            else vs_gfx_rect(x + 7, y + 6, 12, 10, BG);
        } else if (hit) vs_gfx_rect(x, y, 26, 22, INK);
        else frame2(x, y, 26, 22, INK);
        if ((unsigned)k == pos && vs_running()) vs_gfx_rect(x, y + 24, 26, 3, INK);
    }
    /* the knobs */
    static const char *const nm[3] = { "TRACK", "STEPS", "MODE" };
    for (int r = 0; r < 3; ++r) {
        int y = 156 + r * 22, sel = ui.knob_focus == r;
        if (sel) vs_gfx_rect(0, y - 2, VS_W, 21, INK);
        uint8_t c = sel ? BG : INK;
        char kn[3] = { 'K', (char)('1' + r), 0 };
        vs_gfx_text(4, y + 4, kn, c, 1);
        vs_gfx_text_bold(20, y + 1, nm[r], c, 2);
        if (r == 0) scopy(b, vs_track_name((unsigned)ui.track), sizeof b);
        else if (r == 1) sint(b, ui.cr_amount, 1);
        else scopy(b, cr_modes[ui.cr_mode], sizeof b);
        bold_right(VS_W - 4, y + 1, b, c, 2);
        if (r == 1) for (int i = 0; i < 16; ++i)               /* AMOUNT as 16 teeth */
            vs_gfx_rect(110 + i * 5, y + (i < ui.cr_amount ? 3 : 11), 3, i < ui.cr_amount ? 12 : 4, c);
    }
    if (fresh) glitch_rows(56, 222, fresh / 50, fresh / 25);
    /* what the mode does, in plain words */
    static const char *const what[7] = { "ALL: A BIT OF EVERYTHING", "DRIFT: HITS SLIDE A STEP", "SLIP: NOTES SLIP UP/DOWN",
        "STUTTER: HITS ROLL 2-4X", "ERASE: HITS VANISH", "SPAWN: NEW HITS GROW", "ACCENT: ACCENTS FLIP" };
    bottom(now, what[ui.cr_mode % 7]);
    (void)on;
}

/* --- KEYS (a tap of EDIT): the white keys play the track in key and scale --- */
static void draw_key(uint32_t now)
{
    static const char *const nn[13] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "--" };
    unsigned k = vs_key_step(0), sc = vs_scale_step(0);
    struct row r[4];
    char band[24];
    scopy(band, k < 12 ? nn[k] : "", sizeof band); if (k < 12) scat(band, " ", sizeof band);
    scat(band, vs_scale_name(sc), sizeof band);
    r[0].name = "KEY"; scopy(r[0].value, k < 12 ? nn[k] : "TUNE", sizeof r[0].value); r[0].v = (int)k; r[0].max = 12;
    r[1].name = "SCALE"; scopy(r[1].value, vs_scale_name(sc), sizeof r[1].value); r[1].v = (int)sc; r[1].max = 8;
    r[2].name = "OCTAVE"; vs_note_name((unsigned)ui.track, 0, r[2].value);
    r[2].v = vs_state()->param[ui.track][VS_TUNE]; r[2].max = 127;
    r[3].name = "TRACK"; scopy(r[3].value, vs_track_name((unsigned)ui.track), sizeof r[3].value); r[3].v = ui.track; r[3].max = 7;
    for (int i = 0; i < 4; ++i) r[i].locked = 0;
    char head[24]; scopy(head, "KEYS  ", sizeof head); scat(head, vs_track_name((unsigned)ui.track), sizeof head);
    category(head, band, 0, 1, r, -2, now);
    vs_gfx_rect(0, 51, VS_W, 10, BG);
    vs_gfx_text(4, 52, "WHITE KEYS PLAY  OCT: OCTAVE", INK, 1);
}

/* --- the grid's knob card: what K1-K4 just changed, big, for a moment --- */
static void knob_card(uint32_t now)
{
    if (!ui.knob_at || now - ui.knob_at > 1200u) return;
    struct vs_state *s = vs_state();
    static const uint8_t quick[4] = { VS_DRIVE, VS_DTYPE, VS_DECAY, VS_TUNE };
    int k = ui.knob_focus & 3, held = ui.hold_key >= 0;
    int t = held ? ui.hold_track : ui.track;
    char label[12], value[8]; int v = 0, max = 127;
    if (held && k == 3) {                                   /* K4 on a held step: its note */
        int note = pat()->steps[t][ui.hold_step] >> 4;
        scopy(label, "NOTE", sizeof label); vs_note_name((unsigned)t, (unsigned)note, value); v = note; max = 15;
    } else {
        int p = quick[k], val = s->param[t][p];
        if (held) { int lv = vs_lock_get(s->current, (unsigned)ui.hold_step, (unsigned)t, (unsigned)p); if (lv >= 0) val = lv; }
        scopy(label, vs_param_label((unsigned)t, (unsigned)p), sizeof label);
        vs_value_format((unsigned)t, (unsigned)p, val, value); v = val;
    }
    int y0 = held ? 140 : 84, h = held ? 84 : 104;
    vs_gfx_rect(14, y0, 212, h, INK);
    vs_gfx_frame(18, y0 + 4, 204, h - 8, BG);
    char kl[16] = { 'K', (char)('1' + k), ' ', ' ', 0 };
    if (held) {
        char b[20], nb[4]; scopy(b, "LOCK STEP ", sizeof b); sint(nb, ui.hold_step + 1, 2); scat(b, nb, sizeof b);
        vs_gfx_text_bold(26, y0 + 10, b, BG, 1);
        vs_gfx_text_bold(26, y0 + 24, label, BG, 2);
        bold_right(214, y0 + 20, value, BG, vs_gfx_text_bold_width(value, 4) < 100 ? 4 : 3);
    } else {
        scat(kl, label, sizeof kl);
        vs_gfx_text_bold(26, y0 + 10, kl, BG, 2);
        bold_right(214, y0 + 34, value, BG, vs_gfx_text_bold_width(value, 5) < 188 ? 5 : 3);
    }
    frame2(26, y0 + h - 26, 188, 10, BG);
    int f = v * 188 / max; if (f > 0) vs_gfx_rect(26, y0 + h - 26, f > 188 ? 188 : f, 10, BG);
}

/* --- MIXER (ARP tap): K1 picks the track, K2 sets it. A cudgel a track, as
 * tall as the level: the sound fills it from the grip up, a hit jars it, a
 * mute leaves only its outline. c on b: the colors, swapped where K1 is. --- */
#define MIX_W (VS_W / VS_TRACKS)
#define MIX_Y 205                                /* the ground they stand on */
static const char *mix_name(int t) { return vs_track_name((unsigned)t); }
static void cudgel(int t, int x, int off, uint8_t c, uint8_t b, uint32_t now)
{
    static const uint8_t half[33] = { 5, 8, 10, 11, 11, 11, 11, 11, 11, 10, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 6, 6 };
    const int L = 46 + vs_state()->param[t][VS_LEVEL] * 88 / 127, y0 = MIX_Y - 3 - L, hit = !off && hit_flash(t, now);
    const int fill = L - (int)vs_track_activity((unsigned)t) * L / 255, cx = x + MIX_W / 2 + (hit ? ((now / 33u) & 1u ? 1 : -1) : 0);
    for (int j = 0; j < L; ++j) {
        const int q = j * 32 / L, y = y0 + j, hw = j < 2 ? 5 + j * 2 : half[q];
        if (off) { if (j & 1) { vs_gfx_pixel(cx - hw, y, c); vs_gfx_pixel(cx + hw, y, c); } continue; }
        uint8_t *const p = &vs_fb[y * VS_W + cx];          /* written straight in: eight of these are a lot of pixels */
        const int grip = q > 21, wave = 200 + vs_gfx_isin((j * 5 + t * 40) & 255) / 14;
        for (int i = -hw; i <= hw; ++i) {        /* the wood: grain, darker to the right; then the wrapped grip */
            const int g = (i * 8 + wave) & 31;
            const int dark = grip ? q < 31 && ((j + (i + 4) / 4) & 3) == 3 : j && i > -hw && i < hw && (j < fill ? g < 10 || (i > hw / 3 && ((i + j) & 1)) : g < 5 && i > 0);
            p[i] = dark ? b : c;
        }
    }
    if (off) { vs_gfx_hline(cx - 5, y0, 11, c); return; }
    for (int r = 3; r < 16; r += 4) {            /* iron: studs across, spikes at the sides */
        const int hw = half[r], y = y0 + L * r / 32;
        for (int i = r & 4 ? -5 : 0; i <= 5; i += 10) { vs_gfx_rect(cx + i - 2, y - 2, 5, 5, b); vs_gfx_rect(cx + i - 1, y - 1, 3, 3, c); }
        for (int k = 0; k < 2; ++k) { vs_gfx_vline(cx - hw - 1 - k, y - 1 + k, 3 - 2 * k, c); vs_gfx_vline(cx + hw + 1 + k, y - 1 + k, 3 - 2 * k, c); }
    }
    if (hit) for (int i = -2; i <= 2; ++i) { const int k = i < 0 ? -i : i; vs_gfx_line(cx + i * 4, y0 - 4 + k, cx + i * 6, y0 - 11 + 2 * k, c); }   /* the blow */
}
static void draw_mixer(uint32_t now)
{
    const struct vs_state *s = vs_state(); const int sel = ui.track; char b[8];
    top("MIXER  K1 PICK K2 SET", now);
    vs_gfx_rect(0, 18, VS_W, 30, INK);           /* no specks in this one: a still band is a faster screen */
    vs_gfx_text_bold(6, 22, mix_name(sel), BG, 3);
    if (s->mute >> sel & 1) vs_gfx_text_bold(112, 25, "MUTED", BG, 2);
    sint(b, s->param[sel][VS_LEVEL], 1); bold_right(VS_W - 6, 22, b, BG, 3);
    vs_gfx_rect(0, 49, VS_W, MIX_Y - 48, INK);   /* the dark they stand in, as on HOME */
    vs_gfx_hline(0, 48, VS_W, BG);
    for (int t = 0; t < VS_TRACKS; ++t) {
        const int x = t * MIX_W, on = t == sel, off = s->mute >> t & 1;
        if (on) vs_gfx_rect(x, 49, MIX_W, MIX_Y - 48, BG);
        cudgel(t, x, off, on ? INK : BG, on ? BG : INK, now);
        if (on) vs_gfx_rect(x, MIX_Y + 1, MIX_W, 18, INK);
        vs_gfx_text(x + (MIX_W + 1 - vs_gfx_text_width(mix_name(t), 1)) / 2, MIX_Y + 7, mix_name(t), on ? BG : INK, 1);
    }
    bottom_mm(now, 0);
}

/* --- LFO (a tap of LFO): the track's two LFOs, one at a time --- */
static void draw_lfo(uint32_t now)
{
    struct vs_state *s = vs_state();
    int t = ui.track, i = ui.lfo_page;
    const uint8_t *l = s->lfo[t][i];
    struct row r[4];
    r[0].name = "DEST";
    if (l[0]) scopy(r[0].value, vs_param_label((unsigned)t, l[0] - 1u), sizeof r[0].value);
    else scopy(r[0].value, "OFF", sizeof r[0].value);
    r[0].v = l[0]; r[0].max = VS_NPARAM;
    r[1].name = "RATE"; scopy(r[1].value, vs_lfo_rate_name(l[1]), sizeof r[1].value); r[1].v = l[1]; r[1].max = VS_LFO_RATES - 1;
    r[2].name = "DEPTH"; { int d = l[2] - 64; char n[6]; sint(n, d < 0 ? -d : d, 1);
        scopy(r[2].value, d > 0 ? "+" : (d < 0 ? "-" : ""), sizeof r[2].value); scat(r[2].value, n, sizeof r[2].value); }
    r[2].v = l[2]; r[2].max = 127;
    r[3].name = "SHAPE"; scopy(r[3].value, vs_lfo_shape_name(l[3]), sizeof r[3].value); r[3].v = l[3]; r[3].max = VS_LFO_SHAPES - 1;
    for (int k = 0; k < 4; ++k) r[k].locked = 0;
    char head[24]; scopy(head, "LFO  ", sizeof head); scat(head, vs_track_name((unsigned)t), sizeof head);
    category(head, i ? "LFO 2" : "LFO 1", i, 2, r, -2, now);
    /* where it is now: a dot riding the DEPTH bar's middle */
    int on = l[0] && l[2] != 64, x = 20 + (VS_W - 24) / 2 + vs_lfo_value((unsigned)t, (unsigned)i) * ((VS_W - 24) / 2 - 4) / 256;
    if (on) { uint8_t c = ui.knob_focus == 2 ? BG : INK; vs_gfx_rect(x - 2, 63 + 2 * 40 + 24, 5, 12, c); }
    if (!((int32_t)(ui.notice_until - now) > 0 && ui.notice[0]) && !ui.live && !ui.keys)
        bottom(now, "LFO/OCT: LFO 1-2  BLACK KEYS: TRACK");
}

/* --- FILES: one slot per row, the stock projects (S1 on) first --- */
static void draw_files(uint32_t now)
{
    struct vs_state *s = vs_state();
    static int file_top;
    if (!ui.slots_known) files_refresh();
    top("FILES", now);
    /* the project's name, big: K3 moves the box, K4 changes the letter */
    vs_gfx_text_bold(4, 22, "NAME", INK, 1);
    for (int i = 0; i < VS_NAME_LEN; ++i) {
        int x = 38 + i * 16, on = i == ui.name_pos;
        char ch[2] = { s->name[i], 0 };
        if (on) vs_gfx_rect(x - 1, 19, 15, 22, INK);
        else vs_gfx_hline(x, 40, 13, INK);
        vs_gfx_text_bold(x + 1, 22, ch[0] == ' ' ? (on ? "_" : "") : ch, on ? BG : INK, 2);
    }
    vs_gfx_hline(0, 46, VS_W, INK);
    const int rows = 5, rh = 29, ly = 49;
    if (ui.file_cur < file_top) file_top = ui.file_cur;
    if (ui.file_cur >= file_top + rows) file_top = ui.file_cur - rows + 1;
    for (int r = 0; r < rows; ++r) {
        int i = file_top + r, y = ly + r * rh, sel = i == ui.file_cur;
        uint8_t c = sel ? BG : INK;
        if (sel) vs_gfx_rect(0, y, VS_W, rh - 2, INK);
        char n[4]; sint(n, i < VS_STOCKS ? i + 1 : i - VS_STOCKS + 1, 2);
        if (i < VS_STOCKS) n[0] = 'S';
        vs_gfx_text_bold(4, y + 6, n, c, 2);
        vs_gfx_text_bold(40, y + 6, ui.slot_used[i] ? ui.slot_name[i] : "- - -", c, 2);
        if (i == s->slot + VS_STOCKS) vs_gfx_rect(VS_W - 14, y + 10, 6, 6, c);
        if (!sel) dotted(0, y + rh - 2, VS_W);
    }
    static const char *const soft[4] = { "1 LOAD", "2 SAVE", "3 CLEAR", "4 NEW" };
    int x = 4;
    for (int k = 0; k < 4; ++k) {
        int armed = ui.confirm_key == k && (int32_t)(ui.confirm_until - now) > 0;
        x += chip(x, 200, soft[k], armed && ((now / 150u) & 1u), 1) + 4;
    }
    bottom(now, "K1 SLOT  K3 MOVE  K4 LETTER  2 SAVE");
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

/* What he says on HOME: the moment first (saves, keys, Possession), then
 * his lines, a new one every few seconds whether or not the beat runs. */
static const char *home_line(uint32_t now)
{
    if ((int32_t)(ui.seam_until - now) > 0) return "YOU FOUND THE SEAM.";
    if (ui.possessed) return "SOMETHING ELSE IS PLAYING NOW.";
    if (ui.perf & VS_PERF_BLAST) return "YES. LOUDER.";
    if (ui.perf & VS_PERF_STUTTER) return "AGAIN. AGAIN. AGAIN. AGAIN.";
    if (ui.perf & VS_PERF_FILL) return "EVERYTHING AT ONCE.";
    if (ui.saved_at && now - ui.saved_at < 4000u) return "IT WILL REMEMBER.";
    if (ui.loaded_at && now - ui.loaded_at < 4000u) return "IT REMEMBERS YOU.";
    if (vs_state()->current == 12) return "NOT THIS ONE.";
    if (vs_state()->mparam[VS_M_TEMPO] == 66) return "THE ROOM HAS CHANGED.";
    if (asleep(now)) return "AWAITING DESCENT";
    if (his_talk()) return his_talk();
    return usher_lines[(now / 4500u * 7u) % (unsigned)N_LINES];
}

/* Words, wrapped at 19 letters a line and centred between y0 and y1, big if
 * they fit; only the first n letters (n < -9999: all), the rest kept as
 * room so the lines do not move as they are typed. While flip < 260 the
 * letters spin before they settle, like a departures board. Returns 1 while
 * the newest letter is one the bluebird opens its beak on. */
static int words(const char *say, int y0, int y1, int n, int flip, uint8_t c)
{
    char ln[8][24]; int len[8] = { 0 }, nl = 0, open = 0;
    for (const char *p = say; *p && nl < 8;) {
        if (*p == ' ' || *p == '\n') { ++p; continue; }
        int wl = 0;
        while (p[wl] && p[wl] != ' ' && p[wl] != '\n') ++wl;
        if (len[nl] && len[nl] + 1 + wl > 19) { if (++nl >= 8) break; }
        else if (len[nl]) ln[nl][len[nl]++] = ' ';
        for (int k = 0; k < wl && len[nl] < 23; ++k, --n) {
            ln[nl][len[nl]++] = n > 0 || n < -9999 ? p[k] : ' ';   /* not typed yet: room kept */
            if (n == 1) open = p[k] & 1;                     /* every vowel is odd */
        }
        p += wl;
    }
    int lines = nl < 8 ? nl + 1 : 8, scale = lines * 20 <= y1 - y0 ? 2 : 1, lh = scale == 2 ? 20 : 12;
    int y = y0 + (y1 - y0 - lines * lh) / 2 + 1;
    for (int i = 0; i < lines; ++i, y += lh) {
        ln[i][len[i]] = 0;
        for (int k = 0; k < len[i] && flip < 260; ++k)
            if (ln[i][k] != ' ' && (int)(vs_gfx_rand() % 260u) > flip) ln[i][k] = (char)('A' + vs_gfx_rand() % 26u);
        vs_gfx_text_center(VS_W / 2, y, ln[i], c, scale);
    }
    return open;
}

/* HOME: the Magic Maker, the whole screen: an engraving. Level lines, one
 * every four rows, are pushed up by the relief of his hood and his face, and
 * run thick in the light and thin out in the dark. The kick ripples through
 * them and throws the light up from below; the louder the mix, the more of
 * them shiver. His lines of text flip in underneath like a departures board. */

/* The relief of his face: the right half (he is even), a sample every 3
 * pixels; 0 is outside it. Made by hand from soft bumps: brow, nose, cheeks. */
static const uint8_t relief[38][15] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, {42,40,31,0,0,0,0,0,0,0,0,0,0,0,0},
    {74,73,68,60,46,0,0,0,0,0,0,0,0,0,0}, {95,94,90,84,75,61,39,0,0,0,0,0,0,0,0},
    {111,110,107,102,94,84,69,45,0,0,0,0,0,0,0}, {124,123,120,116,109,100,88,71,45,0,0,0,0,0,0},
    {135,134,131,127,121,113,102,88,69,36,0,0,0,0,0}, {138,138,137,134,130,124,115,103,86,63,0,0,0,0,0},
    {153,152,150,146,141,134,125,114,99,80,49,0,0,0,0}, {158,156,152,148,144,139,133,123,110,92,68,0,0,0,0},
    {169,167,164,161,156,149,141,131,119,103,81,47,0,0,0}, {187,183,177,172,165,158,149,138,126,111,91,63,0,0,0},
    {210,203,195,190,184,175,163,150,135,119,100,74,27,0,0}, {213,204,196,195,194,189,180,166,149,130,109,84,46,0,0},
    {205,192,179,175,173,171,168,163,152,137,117,93,58,0,0}, {206,186,165,154,144,139,138,138,137,130,117,96,65,0,0},
    {212,187,159,144,133,126,122,122,124,122,114,97,69,0,0}, {222,192,161,145,134,126,121,120,122,121,114,98,72,0,0},
    {232,200,169,154,142,133,129,128,129,126,117,100,74,0,0}, {239,208,179,169,160,152,147,146,144,138,125,105,76,0,0},
    {244,213,186,178,173,168,165,166,164,154,134,108,75,0,0}, {255,223,192,182,177,174,176,177,171,154,129,101,67,0,0},
    {254,229,201,182,173,171,171,164,151,134,114,89,51,0,0}, {227,212,196,177,161,164,154,139,126,115,100,75,21,0,0},
    {200,190,179,163,158,156,138,119,108,101,87,57,0,0,0}, {187,181,171,155,159,146,124,104,95,89,72,23,0,0,0},
    {187,182,169,163,157,138,113,93,85,77,51,0,0,0,0}, {184,180,170,164,151,130,105,86,76,61,0,0,0,0,0},
    {153,150,147,144,135,118,97,80,65,33,0,0,0,0,0}, {174,170,161,149,135,116,94,74,47,0,0,0,0,0,0},
    {147,146,142,135,123,106,85,58,0,0,0,0,0,0,0}, {138,136,131,124,112,94,69,20,0,0,0,0,0,0,0},
    {146,142,131,117,100,76,37,0,0,0,0,0,0,0,0}, {142,137,122,104,80,45,0,0,0,0,0,0,0,0,0},
    {121,115,101,81,48,0,0,0,0,0,0,0,0,0,0}, {89,85,71,43,0,0,0,0,0,0,0,0,0,0,0},
    {57,50,25,0,0,0,0,0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};
enum { FACE_W = 84, FACE_H = 112, FACE_Y = 92 };              /* on the screen, FACE_Y is its middle */
/* One row of the relief, smoothed between the samples, 16 times finer; two
 * extra at each end. The maw is a pit where the jaw hangs open. */
static void face_row(int y, int maw, int16_t *h)
{
    if (y < 0) y = 0;
    int j = y / 3, v = y % 3;
    if (j > 36) { j = 36; v = 3; }
    for (int ax = 0, i = 0, u = 0; ax < FACE_W / 2 + 2; ++ax, ++u) {
        if (u == 3 && i < 13) { u = 0; ++i; }
        if (u > 3) u = 3;
        const uint8_t *p = &relief[j][i], *q = &relief[j + 1][i];
        int z = p[0] && p[1] && q[0] ? ((p[0] * (3 - u) + p[1] * u) * (3 - v) + (q[0] * (3 - u) + q[1] * u) * v) * 16 / 9 : 0;
        if (maw) { int pit = 484 - ax * ax * 4 - (y - 86) * (y - 86); if (pit > 0) { z -= pit * 3; if (z < 1) z = 1; } }
        h[FACE_W / 2 + 2 + ax] = h[FACE_W / 2 + 2 - ax] = (int16_t)z;
    }
}
static void oval(int cx, int cy, int rx, int ry, uint8_t c)
{
    for (int y = -ry; y <= ry; ++y) { int w = root((ry * ry - y * y) * rx * rx / (ry * ry + 1)); vs_gfx_rect(cx - w, cy + y, 2 * w + 1, 1, c); }
}
/* An eye in its black socket: a heavy lid sloping to the nose (side -1, 1; 0
 * is level), a pupil with a glint. open: 0 shut, 5 as always, 8 wide. */
static void eye(int cx, int cy, int hw, int open, int look, int side)
{
    const int s2 = (hw + 3) * (hw + 3), h2 = hw * hw;
    for (int x = -hw - 2; x <= hw + 2; ++x) { int k = (s2 - x * x) * (open + 3) / s2; vs_gfx_rect(cx + x, cy - k - 1, 1, 2 * k + 2, INK); }
    for (int x = -hw; x <= hw; ++x) {
        const int k = h2 - x * x, t = side * x / 6;
        int up = k * open / h2, lid = 2 + open / 2 + side * x * 3 / (hw + 1);
        if (!open) { vs_gfx_rect(cx + x, cy + k * 3 / h2 - t, 1, 2, BG); continue; }
        if (side && open < 8 && up > lid) up = lid < 0 ? 0 : lid;
        vs_gfx_rect(cx + x, cy - up - t, 1, up + k * (open / 2 + 1) / h2 + 1, BG);
    }
    if (!open) return;
    const int r = open > 4 && open < 8 ? 4 : 3;
    oval(cx + look, cy - 1, r, r, INK);
    if (open > 3) vs_gfx_rect(cx + look - 1, cy - 3, 2, 2, BG);
}
static void fangs(int x0, int x1, int y, int len, int dir)     /* a row of long teeth, down (1) or up (-1) */
{
    for (int x = x0; x < x1; x += 7)
        for (int k = 0; k < len; ++k) { int w = 3 - k * 4 / len; if (w >= 0) vs_gfx_rect(x + 3 - w, y + dir * k, 2 * w + 1, 1, BG); }
}
/* Vox's sigil, h tall, in a pen w wide: six strokes, each a bend through three points, and the ring.
 * The same drawing as IKLwA's: from the 612 by 312 original, measured from the staff and its top. */
static void sigil(int cx, int y0, int h, int w, uint8_t c)
{
    static const int16_t S[6][6] = {
        { 0, 0, 0, 306, 0, 612 }, { -49, 42, 0, 71, 49, 43 }, { -166, 142, -8, 210, 145, 158 }, { -166, 142, -41, 272, 115, 346 }, { -118, 304, 0, 246, 114, 304 }, { 115, 346, 24, 476, 0, 612 } };
    for (int i = 0; i < 6 * 129 + 128; ++i) {
        const int k = i / 129, t = i % 129, u = 128 - t; int x, y;
        if (k < 6) { const int16_t *s = S[k]; x = (s[0] * u * u + 2 * s[2] * u * t + s[4] * t * t) / 1024; y = (s[1] * u * u + 2 * s[3] * u * t + s[5] * t * t) / 1024; }
        else { x = -49 * 16 + vs_gfx_isin(t * 2 + 64) * 33 / 8; y = 380 * 16 + vs_gfx_isin(t * 2) * 29 / 8; }
        vs_gfx_rect(cx + (x * h + 4896 + 612 * 160) / 9792 - 10 - w / 2, y0 + (y * h + 4896) / 9792 - w / 2, w, w, c);
    }
}
/* His other faces: every 13 s one glitches in, stays three seconds, and glitches out. */
enum { F_NONE = -1, F_MAW, F_WHITE, F_SIGIL, F_EYES };
static void other_face(int form, int cx, int fy, uint32_t now)
{
    if (form == F_MAW) {                   /* the jaw hanging open */
        oval(cx, fy + 33, 19, 21, INK);
        fangs(cx - 17, cx + 18, fy + 17, 15, 1);
        fangs(cx - 10, cx + 11, fy + 52, 12, -1);
        for (int e = -1; e <= 1; e += 2) eye(cx + e * 15, fy - 6, 10, 3, 0, e);
    } else if (form == F_WHITE)            /* the one time the red breaks: white light, and two holes in it */
        for (int e = -1; e <= 1; e += 2) oval(cx + e * 15, fy - 6, 12, 7, INK);
    else if (form == F_SIGIL) {            /* Vox's sigil, cut into him: a wide black groove, then the line in it */
        sigil(cx, fy - 42, 112, 11, INK); sigil(cx, fy - 42, 112, 3, BG);
    } else {                               /* every part of him looking */
        static const int8_t at[8][2] = { { -15, -8 }, { 15, -8 }, { 0, -30 }, { -23, 12 }, { 23, 12 }, { 0, 12 }, { -12, 31 }, { 12, 31 } };
        for (int i = 0; i < 8; ++i)
            eye(cx + at[i][0], fy + at[i][1], 8, (now / 140u + (unsigned)i * 5u) % 23u ? 5 : 0, (int)((now / 300u + (unsigned)i) % 7u) - 3, (at[i][0] > 0) - (at[i][0] < 0));
    }
}
/* The engraving itself, down to where his words begin. */
static void engrave(int cx, int kick, int shiver, int sway, int form, int away)
{
    const uint8_t ink = form == F_WHITE ? C_FLASH : BG;
    const int g = kick / 64;                                    /* 0..3: the hood swells */
    int lx = -80, ly = -60, lz = 75;                            /* where the light is: over his shoulder, */
    if (kick > 150) { lx = 0; ly = 105; lz = 70; }              /* below him on the kick, */
    else if (talk_turn() == 2) { lx = 110; ly = -20; lz = 60; } /* or on her side while she talks */
    for (int y = 22; y < 190; y += 4) {
        const int d = y - 22, hw = (d < 70 ? root(d * 140 - d * d) * 78 / 70 : 78 + (d - 70) * 4 / 9) + g;
        const int fy = y - FACE_Y + FACE_H / 2, face = !away && fy >= 0 && fy < FACE_H, amp = (int)(vs_gfx_rand() & 63u) < shiver ? 5 : 0;
        int16_t up[FACE_W + 4], at[FACE_W + 4], dn[FACE_W + 4];
        if (face) { face_row(fy - 2, form == F_MAW, up); face_row(fy, form == F_MAW, at); face_row(fy + 2, form == F_MAW, dn); }
        for (int x = -hw + 1, last = -99, r = 0, l = 0, was = 0; x < hw; ++x) {
            const int ax = x < 0 ? -x : x, fx = x + FACE_W / 2 + 2;
            const int rr = hw * hw - ax * ax;                   /* r: its root, followed along the row */
            while (r * r > rr) --r;
            while ((r + 1) * (r + 1) <= rr) ++r;
            int h = r * 20 / (hw + 1);
            if (ax > 44) h += vs_gfx_isin(ax * 7 + sway) / 64;
            const int skin = face && ax < FACE_W / 2 ? at[fx] : 0;
            if ((x & 1) || (skin > 0) != was) {                 /* the light, every other column: 0 is dark */
                was = skin > 0;
                if (skin > 0) {                                 /* his face, by how it faces the light */
                    const int gx = (at[fx + 2] - at[fx - 2]) * 2 / 9, gy = (dn[fx] - up[fx]) * 2 / 9;
                    int n2 = gx * gx + gy * gy + 4096, sh = 0;
                    while (n2 > 65535) { n2 >>= 2; ++sh; }
                    l = (64 * lz - gx * lx - gy * ly) / (root(n2) << sh);
                    l = l <= 0 ? 14 : (l * l / 128 + l) * 9 / 16 + 14;
                } else {                                        /* the hood, round the opening and its hem */
                    const int oy = y - h - FACE_Y + 16, q = away ? 99999 : ax * ax * 17 + oy * oy * 9;
                    l = q < 39200 ? 0 : q < 43900 ? 100 : (vs_gfx_isin(ax * 6 + sway + y) * 19 >> 6) + 46 - x / 4;
                    if (l && l < 17) l = 17;
                }
            }
            if (skin > 0) h = 4 + skin / 204;
            if (l && kick > 35) h += vs_gfx_isin(ax * 6 - y * 3) * kick / 9000;   /* the kick, running through */
            if (amp) h += (int)(vs_gfx_rand() % (unsigned)amp) - 2;
            const int py = y - h, w = l < 16 ? 0 : l < 44 ? 1 : l < 86 ? 2 : 3;
            if (w) {
                int a = py, z = py;                             /* joined to the column before, unless it is a jump */
                if (last > py && last - py < 6) z = last;
                if (last < py && py - last < 6) a = last;
                for (z += w; a < z; ++a) if (a >= 0 && a < 166) vs_fb[a * VS_W + cx + x] = ink;
            }
            last = py;
        }
    }
}

static void draw_home(uint32_t now)
{
    vs_gfx_clear(INK);
    int kick = (int)vs_track_activity(0), peak = (int)vs_output_peak();
    const uint8_t *mp = vs_state()->mparam;
    int rage = mp[VS_M_DRIVE] + mp[VS_M_BITS] + mp[VS_M_SHAPE];   /* BLuDGEON: 0..381, he takes it badly */
    const int hears = talk_turn() == 2, talks = talk_turn() == 1 && now - ui.cue_at < 2200u, away = vs_state()->current == 12;   /* pattern 13: turned away */
    const int gape = talks ? (int)(now / 110u * 5u % 7u) : 0;
    peak += rage / 2;
    if (talks) peak += 90 + gape * 22;                             /* he talks: more lines shiver */
    const int cx = VS_W / 2, fy = FACE_Y - 17;
    /* now and then, another face: glitching in, held a moment, glitching out */
    uint32_t ph = now % 13000u;
    int form = F_NONE, edge = 0;
    if (ph >= 9440u && !away) {
        uint32_t t = ph - 9440u;
        form = (int)((now / 13000u * 7u + 1u) % 4u);
        edge = t < 280u ? 280 - (int)t : (t > 3280u ? (int)t - 3280 : 0);
        if (edge && (vs_gfx_rand() % 280u) < (unsigned)edge) form = F_NONE;   /* flickering between */
    }
    if (ph < 9440u && rage > 40) {         /* BLuDGEON: the other faces break through, each for most of a second */
        static uint32_t burst; static uint8_t which;
        if (ph < 8500u && now - burst >= 900u && (int)(vs_gfx_rand() % 2700u) < rage - 40) { burst = now; which = vs_gfx_rand() & 3u; }
        if (now - burst < 900u) { form = which; edge = rage / 2; }
    }
    if (ui.possessed) { form = F_WHITE; edge = (vs_gfx_rand() & 3u) ? 0 : 200; }   /* possessed: the white face holds */
    engrave(cx, kick, 1 + peak / 30, (int)(now / 14u) + (hit_flash(1, now) ? 40 : 0), form, away && form < 0);   /* snares jolt the folds */
    if (form >= 0) other_face(form, cx, fy, now);
    else if (!away) {
        const int shut = asleep(now) || (now % 5200u) < 130u;
        if (talks) oval(cx, fy + 30, 9, 2 + gape, INK);
        for (int e = -1; e <= 1; e += 2) {
            eye(cx + e * 15, fy - 6, 10, shut ? 0 : kick > 150 ? 8 : 5, hears ? 5 : kick > 150 ? 0 : (int)(now / 900u % 5u) - 2, e);
            if (asleep(now)) continue;
            const int tx = cx + e * 16, pos = (int)((now / 30u * (unsigned)(2 + peak / 64) / 2u + (unsigned)(e + 1) * 11u) % 42u);
            vs_gfx_rect(tx - 1, fy, 4, 46, INK); vs_gfx_rect(tx, fy, 2, 46, BG);              /* a tear, and the drop on it */
            vs_gfx_rect(tx - 2, fy + pos, 6, 7, INK); vs_gfx_rect(tx - 1, fy + pos + 1, 4, 5, BG);
        }
    }
    if (rage > 24) glitch_rows(0, 166, rage / 24, rage / 12);      /* BLuDGEON: he tears more the harder it is pushed */
    if (edge || (form >= 0 && (vs_gfx_rand() & 3u) == 0)) {          /* tearing: slices thrown wide, a few blocks flipped */
        glitch_rows(0, 166, 4 + edge / 20, 10 + edge / 6);
        for (int k = 0; k < 1 + edge / 70; ++k) {
            int bx = (int)(vs_gfx_rand() % 200u), by = (int)(vs_gfx_rand() % 150u), bw = 12 + (int)(vs_gfx_rand() % 40u), bh = 2 + (int)(vs_gfx_rand() % 10u);
            for (int y = by; y < by + bh; ++y) for (int x = bx; x < bx + bw && x < VS_W; ++x) { uint8_t *q = &vs_fb[y * VS_W + x]; *q = *q == INK ? BG : INK; }
        }
    }
    /* his words, flipping in */
    vs_gfx_rect(0, 166, VS_W, VS_H - 166, BG);
    static const char *shown; static uint32_t shown_at;
    const char *say = home_line(now);
    if (say != shown) { shown = say; shown_at = now; }
    words(say, 166, 216, -99999, now - shown_at < 260u ? (int)(now - shown_at) : 260, INK);
    {   /* BLuDGEON along the bottom: the knob turned last is inverted */
        static const char *const nm[3] = { "DRV", "CRSH", "SNRL" };
        static const uint8_t bp[3] = { VS_M_DRIVE, VS_M_BITS, VS_M_SHAPE };
        vs_gfx_rect(0, 218, VS_W, 22, INK);
        vs_gfx_text_bold(4, 221, "BLuDGEON", BG, 2);
        for (int k = 0; k < 3; ++k) {
            char n[4]; sint(n, mp[bp[k]], 1);
            int x = 122 + k * 40, on = ui.knob_focus == k && now - ui.knob_at < 1500u;
            if (on) vs_gfx_rect(x - 3, 219, 39, 20, BG);
            vs_gfx_text_bold(x, 220, nm[k], on ? INK : BG, 1);
            vs_gfx_text_bold(x, 230, n, on ? INK : BG, 1);
        }
    }
    vs_crt_state.shake = kick > 220 || rage > 300 ? (int)(vs_gfx_rand() % 3u) - 1 : 0;
}

/* --- Boot: CUdGEL in blood. The drips run down, drops fall, then the
 * whole name bleeds away down the screen, each column at its own speed.
 * Then a bluebird drops onto a branch and says the creed as it is typed,
 * the same bird as in IKLwA. It all stays until BOOT_MS. --- */
static const uint32_t bird[21] = {               /* 32 across, the left one in the top bit; the beak is drawn apart, it moves */
    0x00003f00, 0x0000ffc0, 0x0001ffe0, 0x0003fce0, 0x0003fce0, 0x0003ffe0, 0x0007ffe0, 0x001fffe0, 0x007fffc0, 0x01dfffe0,
    0x03cfffe0, 0x07e7ffe0, 0x0ff1ffe0, 0x1bf83fc0, 0x31fe3fc0, 0x787eff80, 0xf81fff00, 0xf003fc00, 0xc0009000, 0x00009000,
    0x0001b000
};
static uint32_t boot_rs;
static unsigned brnd(void) { uint32_t x = boot_rs; x ^= x << 13; x ^= x >> 17; x ^= x << 5; boot_rs = x; return x; }
static void splat(int cx, int cy, int r, int n)
{
    for (int i = 0; i < n; ++i) {
        int dx = (int)(brnd() % (2u * (unsigned)r)) - r, dy = (int)(brnd() % (2u * (unsigned)r)) - r / 2, sz = 1 + (int)(brnd() % 3u);
        if (dx * dx + dy * dy * 4 < r * r) vs_gfx_rect(cx + dx, cy + dy, sz, sz, BG);
    }
}
static void draw_boot(uint32_t now)
{
    uint32_t t = now - ui.boot_start;
    const int ty = 76, y1 = ty + 42;
    vs_gfx_clear(INK);
    vs_gfx_text_bold(VS_W / 2 - vs_gfx_text_bold_width("CUdGEL", 5) / 2, ty, "CUdGEL", BG, 5);
    boot_rs = 99;                                            /* the same wounds every frame */
    for (int y = ty - 2; y < y1; ++y)                        /* chewed edges */
        for (int x = 1; x < VS_W - 1; ++x) {
            uint8_t *q = &vs_fb[y * VS_W + x];
            if (*q == BG && (q[-1] == INK || q[1] == INK || q[-VS_W] == INK) && brnd() % 4u == 0) *q = INK;
            else if (*q == INK && (q[-1] == BG || q[1] == BG) && brnd() % 7u == 0) *q = BG;
        }
    int grow = t < 1500u ? (int)t * 256 / 1500 : 256;        /* the runs lengthen */
    for (int x = 1; x < VS_W - 3; ++x) {
        int low = -1;
        for (int y = ty; y < y1; ++y) if (vs_fb[y * VS_W + x] == BG && vs_fb[(y + 1) * VS_W + x] == INK) low = y;
        if (low < 0 || (int)(brnd() % 100u) >= 55) continue;
        int len = (4 + (int)(brnd() % 22u)) * grow / 256, w = 2 + (int)(brnd() % 2u);
        vs_gfx_rect(x, low + 1, w, len, BG);
        vs_gfx_rect(x - 1, low + len, w + 2, 4, BG);
        if (brnd() % 3u == 0 && grow == 256)                  /* a drop falling off it */
            vs_gfx_rect(x, low + len + 6 + (int)((t / 18u + (unsigned)x * 7u) % 40u), w, 3, BG);
        x += 4;
    }
    splat(60, 70, 40, 60); splat(190, 120, 40, 50);
    /* The device build knows its version (VERSION, via fm1_open's version.h);
     * the host tests and the browser preview don't, so their pictures stay put. */
#ifdef VS_FW_VERSION
    vs_gfx_text_center(VS_W / 2, 176, "by VoXTECH  v" VS_FW_VERSION, BG, 1);
#else
    vs_gfx_text_center(VS_W / 2, 176, "by VoXTECH", BG, 1);
#endif
    if (t > 1900u) {                                         /* bleeding away */
        uint32_t bt = t - 1900u;
        uint8_t col[VS_H];
        for (int x = 0; x < VS_W; ++x) {
            unsigned h = (unsigned)(x / 3) * 2654435761u >> 28;
            int sft = (int)(bt * bt * (1u + (h & 3u)) / 12000u), top = -1;
            for (int y = 0; y < VS_H; ++y) { col[y] = vs_fb[y * VS_W + x]; if (top < 0 && col[y] == BG) top = y; }
            for (int y = 0; y < VS_H; ++y) {
                int src = y - sft;
                vs_fb[y * VS_W + x] = src >= 0 ? col[src] : INK;
            }
            if (top >= 0 && (h & 12u) == 12u && x % 3 == 0 && bt < 1100u)   /* a thin run left behind */
                for (int y = top + sft - 36; y < top + sft && y < VS_H; ++y) if (y >= top && (y & 7) != 0) vs_fb[y * VS_W + x] = BG;
        }
    }
    if (t > 3400u) {                                         /* the name is gone: the bird lands, then speaks */
        const int y = t < 3800u ? 25 - (int)(3800u - t) / 5 : 25;
        const int say = words("I SEEK THE MAGIC MAKER SO I MAY KNOW HIS NAME AND EVADE HIS BEWITCHMENT. HE SPEAKS THROUGH THE TERROR OF OUR BARENESS.",
              82, 226, ((int)t - 4100) / 45, 260, BG);
        for (int i = 0; i < 21; ++i)
            for (int k = 0; k < 32; ++k) if (bird[i] << k >> 31) vs_gfx_rect(88 + k * 2, y + i * 2, 2, 2, C_BLUE);
        vs_gfx_rect(142, y + 8 - say * 2, 6, 2, C_BLUE); vs_gfx_rect(142, y + 10 + say * 2, 6 - say * 2, 2, C_BLUE);
        vs_gfx_rect(60, 65, 120, 2, BG);
    }
}

/* --- The whole-mix performance moves take the screen: a black bar across it
 * with one word, and each its own damage. SWARM (fill): the screen crawls
 * with specks. RELAPSE (beat repeat): one slice of the screen repeats down it,
 * stepping with the beat. RUPTURE (blast): it shakes and flashes negative on
 * the kick. SHATTER (FX + a track's key): shards knocked loose, more of them
 * the longer it is held. POSSESSED (hold LFO): all of it at once, torn rows, and the white
 * face bursting through whatever page is up. */
static void flip_block(int bx, int by, int bw, int bh)
{
    for (int y = by; y < by + bh && y < VS_H; ++y)
        for (int x = bx; x < bx + bw && x < VS_W; ++x) { uint8_t *q = &vs_fb[y * VS_W + x]; *q = *q == INK ? BG : INK; }
}
static void perf_overlay(uint32_t now)
{
    int pos = ui.possessed, kick = (int)vs_track_activity(0);
    unsigned pf = ui.view == VIEW_PUNCH ? 0 : ui.perf | (vs_lane_now() & 7u);   /* the lane shakes the screen, no word */
    static uint32_t sh_at;
    if (!ui.shatter) sh_at = now;
    if (!pos && !pf && !ui.shatter) return;
    if (pos && ui.view != VIEW_USHER && (now % 700u) < 170u) draw_home(now);   /* he comes through */
    if (pf & VS_PERF_FILL || pos)                        /* SWARM */
        for (int k = 0; k < 260 + kick * 2; ++k) {
            int x = (int)(vs_gfx_rand() % VS_W), y = (int)(vs_gfx_rand() % VS_H);
            vs_gfx_rect(x, y, 2, 2, (k & 3) ? INK : BG);
        }
    if (pf & VS_PERF_STUTTER || pos) {                   /* RELAPSE: one slice, over and over */
        int band = 26, src = (int)((now / 125u) * 37u % (unsigned)(VS_H - band));
        for (int y = 0; y < VS_H; ++y) {
            int sy = src + (y % band);
            if (((y / band) & 1) == 0 && y / band != src / band) {
                int dx = ((y / band) * 9 + (int)(now / 125u)) % 13 - 6;
                for (int x = 0; x < VS_W; ++x) { int sx = x - dx; vs_fb[y * VS_W + x] = vs_fb[sy * VS_W + (sx < 0 ? 0 : sx >= VS_W ? VS_W - 1 : sx)]; }
            }
        }
    }
    if (pf & VS_PERF_BLAST || pos) {                     /* RUPTURE */
        vs_crt_state.shake = (int)(vs_gfx_rand() % 9u) - 4;
        if (kick > 150) vs_crt_state.invert ^= 1;
    }
    if (ui.shatter)                                      /* SHATTER */
        for (unsigned k = 0; k < 4 + (now - sh_at > 2400u ? 16u : (now - sh_at) / 150u); ++k)
            flip_block((int)(vs_gfx_rand() % VS_W), (int)(vs_gfx_rand() % VS_H), 4 + (int)(vs_gfx_rand() % 40u), 4 + (int)(vs_gfx_rand() % 24u));
    if (pos) {
        glitch_rows(0, VS_H, 14, 40);
        for (int k = 0; k < 6; ++k) flip_block((int)(vs_gfx_rand() % VS_W), (int)(vs_gfx_rand() % VS_H), 10 + (int)(vs_gfx_rand() % 70u), 2 + (int)(vs_gfx_rand() % 14u));
        if ((vs_gfx_rand() & 15u) == 0) vs_crt_state.invert ^= 1;
    }
    if (!pos && !(pf & ui.perf) && !ui.shatter) return;
    const char *word = pos ? "POSSESSED" : ui.shatter ? "SHATTER" : (pf & VS_PERF_BLAST) ? "RUPTURE" : (pf & VS_PERF_STUTTER) ? "RELAPSE" : "SWARM";
    int jy = pos ? (int)(vs_gfx_rand() % 9u) - 4 : 0, y = 98 + jy;
    vs_gfx_rect(0, y, VS_W, 46, INK);
    vs_gfx_rect(0, y + 2, VS_W, 1, BG); vs_gfx_rect(0, y + 43, VS_W, 1, BG);
    int tw = vs_gfx_text_bold_width(word, 4), jx = pos || (pf & VS_PERF_BLAST) ? (int)(vs_gfx_rand() % 7u) - 3 : 0;
    if (pf & VS_PERF_STUTTER && !pos && ((now / 125u) & 1u)) jx += 3;   /* the word stammers on the repeat */
    vs_gfx_text_bold((VS_W - tw) / 2 + jx, y + 7, word, BG, 4);
    if (pos) glitch_rows(y, y + 46, 3, 8);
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
    hits_update(now);
    if (ui.view == VIEW_BOOT) { draw_boot(now); return; }
    vs_gfx_clear(BG);
    switch (ui.view) {
    case VIEW_SEQ: draw_seq(now); break;
    case VIEW_SOUND: draw_sound(now); break;
    case VIEW_FX: draw_fx(now); break;
    case VIEW_FILE: draw_files(now); break;
    case VIEW_BASS: draw_corrupt(now); break;
    case VIEW_MIX: draw_mixer(now); break;
    case VIEW_LFO: draw_lfo(now); break;
    case VIEW_SONG: draw_song(now); break;
    case VIEW_USHER: draw_home(now); break;
    case VIEW_KEY: draw_key(now); break;
    case VIEW_PUNCH: draw_punch(now); break;
    default: draw_glo(now); break;
    }
    perf_overlay(now);
}
