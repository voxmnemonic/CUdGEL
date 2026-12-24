/* Host test: the link. The real host driver against usb_model.h, and what a
 * second FM-1 makes of the MIDI it is sent. */
#include <stdlib.h>
#include "usb_model.h"
#include "../engine/vs_engine.h"

static uint32_t fm1_millis(void) { return host_ms; }
static void fm1_device_delay(unsigned ms) { host_ms += ms; }
#include "../firmware/fm1_usb_host.h"

static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); ++fails; } } while (0)
#define N 128
static uint8_t scratch[UH_CFG_BYTES];
static int32_t pcm[2 * N];
static unsigned blocks;
static void run(int n) { while (n--) { vs_render(pcm, N); uh_poll(); if (++blocks % 3u) host_ms += 3; else host_ms += 2; uh_task(host_ms, scratch); } }
static int st_of(int i) { return (int)(usbm.out[i] >> 8 & 0xff); }
static int count(int from, int status) { int n = 0; for (int i = from; i < usbm.outs; ++i) n += st_of(i) == status; return n; }
static int find(int from, int status) { for (int i = from; i < usbm.outs; ++i) if (st_of(i) == status) return i; return -1; }

/* The partner: a pattern queued by Program Change starts at its next bar (96
 * clocks). At every bar it must be on the pattern Cudgel plays. */
static uint8_t master_pat[4096]; static int master_bars;
static void follow(const char *what, int blocks_n)
{
    int from = usbm.outs; master_bars = 0;
    vs_transport(1);
    unsigned last = 0xff;
    for (int i = 0; i < blocks_n; ++i) {
        run(1);
        unsigned now = vs_lane_now() >> 4 & 15u;      /* the bar's step */
        if (vs_running() && now == 0 && last != 0 && master_bars < 4096) master_pat[master_bars++] = vs_state()->current;
        last = vs_running() ? now : 0xffu;
    }
    vs_transport(0); run(4);
    int i = find(from, 0xfa), clocks = 0, bars = 0, cur = -1, queued = -1, ok = i > 0;
    for (int k = from; k < i; ++k) if (st_of(k) == 0xc9) cur = (int)(usbm.out[k] >> 16 & 0xff);
    for (int k = i; k < usbm.outs && ok && st_of(k) != 0xfc; ++k) {
        if (st_of(k) == 0xc9) queued = (int)(usbm.out[k] >> 16 & 0xff);
        if (st_of(k) == 0xf8 && clocks++ % 96 == 0) {
            if (bars && queued >= 0) { cur = queued; queued = -1; }
            if (bars < master_bars && cur != master_pat[bars]) { printf("%s: bar %d, partner on %d, CUdGEL on %d\n", what, bars, cur, master_pat[bars]); ok = 0; }
            ++bars;
        }
    }
    if (!ok || abs(bars - master_bars) > 1 || bars < 4) { printf("FAIL: %s (%d bars, %d here)\n", what, bars, master_bars); ++fails; }
}

int main(void)
{
    vs_engine_init();
    struct vs_state *s = vs_state();
    run(200);
    CHECK(!usbm.attached && !usbm.outs, "off at boot: the port is left alone");

    uh.want = 1; run(300);
    CHECK(usbm.attached && !uh.run, "waits with nothing on the cable");
    usbm.deaf = 1;                                        /* it answers only after a second reset */
    usbm_plug(usbm_midi, sizeof usbm_midi); run(100);
    CHECK(uh.run && usbm.configured == 1 && usbm.txtype == 0x23 && usbm.resets == 2, "finds the FM-1's MIDI endpoint");
    CHECK(find(0, 0xc9) >= 0 && !count(0, 0xfa) && count(0, 0xf8) > 5, "stopped: pattern and free clock, no Start");

    /* the clock: 24 a beat whatever the swing, tied to the steps */
    vs_engine_new_project(); vs_engine_apply_all();
    vs_mparam_set(VS_M_TEMPO, 120); vs_mparam_set(VS_M_SWING, 90);
    s->pattern[0].steps[0][0] = VS_STEP_ON | VS_STEP_ACCENT; s->pattern[0].steps[1][4] = VS_STEP_ON | 3u << 2;
    int from = usbm.outs;
    vs_transport(1); run(3446);                           /* ten seconds: 480 clocks */
    int fa = find(from, 0xfa), n = count(fa, 0xf8);
    CHECK(fa > 0 && st_of(fa - 1) == 0xc9 && st_of(fa + 1) == 0xf8, "PLAY: pattern, Start, then the clock of step 1");
    printf("clocks in 10 s at 120: %d\n", n);
    CHECK(n >= 479 && n <= 482, "24 clocks a beat with swing");
    int hits = 0, offs = 0, clocks = 0, at = 1;
    for (int i = fa; i < usbm.outs; ++i) {
        uint32_t e = usbm.out[i]; int note = (int)(e >> 16 & 0xff);
        if (st_of(i) == 0xf8) ++clocks;
        if (st_of(i) == 0x99) { ++hits; if (note == 36 && (clocks % 96 != 1 || e >> 24 != 127)) at = 0; }
        if (st_of(i) == 0x89) ++offs;
        if ((e & 15) != (uint32_t)st_of(i) >> 4) at = 0;
    }
    CHECK(at, "the kick lands on its bar's first clock, accent 127, packets well formed");
    CHECK(hits == 25 && abs(hits - offs) <= 1, "one kick and four ratchets a bar, each with its note off");   /* 5 bars */
    from = usbm.outs; vs_transport(0); run(200);
    CHECK(count(from, 0xfc) == 1 && st_of(find(from, 0xfc)) == 0xfc && count(from, 0xf8) > 10, "STOP once; the clock runs on");

    /* what comes in is not sent on; a pad is */
    from = usbm.outs; vs_trigger_midi(0, 100); run(20);
    CHECK(count(from, 0x99) == 0, "an incoming note is not echoed");
    vs_trigger(3, 88); run(20);
    CHECK(count(from, 0x99) == 1 && usbm.out[find(from, 0x99)] == 0x58279909u, "a pad hit goes out");
    from = usbm.outs; vs_perf(VS_PERF_BLAST | VS_PERF_POSSESS); run(3); vs_perf(0); run(3);
    CHECK(count(from, 0xb9) == 4, "performance moves, on and off");

    /* patterns: queued by hand, and a song of short entries */
    from = usbm.outs; vs_pattern_select(6); run(3);
    CHECK(usbm.out[find(from, 0xc9)] == 0x0006c90cu, "a pattern picked while stopped goes out at once");
    vs_transport(1); run(300); vs_pattern_select(9); from = usbm.outs; run(2);
    CHECK(find(from, 0xc9) >= 0 && s->current == 6, "a queued pattern goes out before its bar"); vs_transport(0); run(5);
    static const struct vs_song_step song[] = { {1,1},{2,2},{3,1},{3,1},{0,1},{5,3} };
    memcpy(s->song, song, sizeof song); s->song_len = 6; s->song_on = 1; s->song_stop = 0;
    follow("song, looping", 14000);
    s->song_stop = 1; follow("song, to its end", 9000);
    vs_mparam_set(VS_M_TEMPO, 250); s->song_stop = 0; follow("song at 250 BPM", 8000);
    s->song_on = 0;

    /* behind an incoming clock: the partner gets 24 a beat of that */
    vs_mparam_set(VS_M_TEMPO, 120); vs_mparam_set(VS_M_SWING, 0);
    vs_clock_step(); run(3); vs_transport(1); from = usbm.outs;
    for (int k = 0; k < 64; ++k) { vs_clock_step(); run(60); }     /* slower than TEMPO */
    n = count(from, 0xf8); printf("clocks for 64 steps of a slower incoming clock: %d\n", n);
    CHECK(n >= 383 && n <= 386, "follows an incoming clock"); vs_transport(0); run(200);

    /* trouble: a busy device, errors, a stall, the cable */
    vs_transport(1); run(50); from = usbm.outs; usbm.nak = 60; usbm.err = 5; run(400);
    CHECK(uh.run && count(from, 0xf8) > 30 && !usbm.bad, "a busy device loses nothing"); 
    usbm.stall = 1; run(5); CHECK(!uh.run, "a stall ends the session");
    usbm.stall = 0; from = usbm.outs; run(3500);
    CHECK(uh.run && find(from, 0xfa) > 0, "found again, and joins the running pattern");
    fa = find(from, 0xfa); CHECK(st_of(fa - 1) == 0xc9 && st_of(fa + 1) == 0xf8, "joins with pattern, Start, clock");
    usbm.plugged = 0; run(30); CHECK(!uh.run && uh.on, "unplugged: waiting again");
    usbm.frozen = 1; usbm_plug(usbm_midi, sizeof usbm_midi); run(200); CHECK(!uh.run, "no frames: not trusted");
    usbm.frozen = 0; usbm.plugged = 0; run(100);
    usbm.deaf = 0; usbm_plug(usbm_alt, sizeof usbm_alt); run(100);
    CHECK(uh.run && usbm.alt == 1 && usbm.txtype == 0x32 && uh.max == 4, "an interrupt endpoint on another setting");
    usbm.plugged = 0; run(100); usbm_plug(usbm_stick, sizeof usbm_stick); run(100);
    int r = usbm.resets; run(2000); CHECK(!uh.run && usbm.resets == r, "a USB stick is left alone");
    usbm.plugged = 0; run(100);
    for (int cut = 0; cut < (int)sizeof usbm_midi; ++cut) {           /* descriptors cut short or odd */
        static uint8_t d[sizeof usbm_midi]; memcpy(d, usbm_midi, sizeof d); d[cut] ^= (uint8_t)(cut * 37 + 1);
        usbm_plug(d, cut < 9 ? (int)sizeof d : cut); run(60); usbm.plugged = 0; run(60);
    }
    usbm_plug(usbm_midi, sizeof usbm_midi); run(100); CHECK(uh.run, "still works after that");
    uh.want = 0; run(2); from = usbm.outs; run(50);
    CHECK(!usbm.attached && !uh.run && usbm.outs == from, "off: the port is released, nothing is sent");
    if (fails) return 1;
    printf("link: all checks passed (%d events in %d packets)\n", usbm.outs, usbm.packets);
    return 0;
}
