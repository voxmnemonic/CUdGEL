/* Host test: a very long, very careless night. The whole firmware (screen.c, UI,
 * engine, storage) with random hands on the panel, random MIDI, saves
 * with the power cut at any write, and restarts. Under ASan and UBSan, after
 * every turn of the control loop:
 *   - the project in use is one a save can be loaded from again
 *   - the sound stays within its 24 bits, and dies away once stopped
 *   - after a power cut the last complete save is still there
 * stress_test [seed] [minutes] [midi log to write or read]
 * With IRQ=1 in the environment the audio also cuts into the control loop at any
 * instruction, as its interrupt does; then a seed no longer repeats exactly. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/time.h>
#include "fm1.h"
#include "instrument.h"
#include "velvet/vs_engine.h"
#include "velvet/vs_ui.h"

/* ---- the hardware ---- */
static uint32_t seed = 1;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed >> 4; }
static unsigned pick(unsigned n) { return rnd() % n; }
static int chance(unsigned one_in) { return rnd() % one_in == 0; }

static uint8_t part[536576];
static int cut = -1;                                      /* writes and erases left before the power goes */
static uint32_t now_ms; static double ms_f;
static void block(void);
static int dying(void) { if (cut < 0) return 0; if (!cut) return 1; --cut; return 0; }
uint32_t fm1_flash_size(void) { return sizeof part; }
int fm1_flash_read(uint32_t o, void *d, size_t n) { if (o + n > sizeof part) abort(); memcpy(d, part + o, n); return 0; }
static void mine(uint32_t o, size_t n) { if (o < GROOVE_SAMPLE_OFFSET || o + n > GROOVE_LIBRARY_OFFSET) { printf("FAIL: flash outside our part, %x\n", (unsigned)o); exit(1); } }
int fm1_flash_erase(uint32_t o)
{
    mine(o, 4096); if (o % 4096) abort();
    if (dying()) { memset(part + o, 0xff, pick(4096)); return -1; }
    memset(part + o, 0xff, 4096);
    for (int i = 0; i < 12; ++i) block();                 /* some 40 ms, and the music plays on */
    return 0;
}
int fm1_flash_write(uint32_t o, const void *d, size_t n)
{
    mine(o, n);
    int dead = dying(); if (dead) n = pick((unsigned)n);
    const uint8_t *s = d;
    for (size_t i = 0; i < n; ++i) { if ((part[o + i] & s[i]) != s[i]) { printf("FAIL: flash written twice\n"); exit(1); } part[o + i] &= s[i]; }
    if (!dead) block();
    return dead ? -2 : 0;
}
static struct fm1_controls panel;
void fm1_controls_init(void) {}
void fm1_controls_read(struct fm1_controls *c) { *c = panel; memset(panel.encoders, 0, sizeof panel.encoders); }
void fm1_led_set(unsigned k, int on) { if (k > 40) abort(); (void)on; }
void fm1_screen_init(void) {}
int fm1_screen_pending(void);
int fm1_screen_pending(void) { return 0; }
void fm1_screen_fill(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
int fm1_screen_submit(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t *p, size_t c) { if (x + w > 240 || y + h > 240 || c < w * h) abort(); (void)p; return chance(5000) ? -1 : 0; }
static uint32_t asked;
uint32_t fm1_millis(void) { return now_ms + ++asked / 256; }     /* it moves on with every ask */
void fm1_audio_stats_read(struct fm1_audio_stats *s) { memset(s, 0, sizeof *s); }
static FILE *midi_log; static char midi_line[64]; static double midi_at = -1;
static unsigned usb_full;
int fm1_midi_send(const uint8_t *m, size_t n) { (void)m; (void)n; return 0; }
#ifndef IKLWA
static int ble_on, ble_ready;
#endif
int fm1_midi_send_port(unsigned p, const uint8_t *m, size_t n)
{
    if (usb_full && chance(2)) { --usb_full; return -2; }
    if (p == FM1_MIDI_USB && m[0] == 0xf0) return n > 128 ? (abort(), 0) : 0;
#ifndef IKLWA
    if (p == FM1_MIDI_BLE && !ble_ready) return -1;
    if (midi_log) { fprintf(midi_log, "%.2f", ms_f); for (size_t i = 0; i < n; ++i) fprintf(midi_log, " %02x", m[i]); fputc('\n', midi_log); }
#endif
    return 0;
}
int fm1_ble_disconnect(void) { return 0; }
int fm1_ble_forget_bonds(void) { return 0; }
int fm1_bluetooth_configure(unsigned f) { (void)f; return 0; }
int groove_master_update(unsigned adc) { (void)adc; return chance(400); }
unsigned fm1_engine_output_level(void) { return pick(128); }
void fm1_bluetooth_get_status(struct fm1_bluetooth_status *s) { memset(s, 0, sizeof *s); }
#ifdef IKLWA
int fm1_ble_set_role(enum fm1_ble_role r) { (void)r; return 0; }
int fm1_ble_scan(void) { return 0; }
int fm1_ble_connect(unsigned i) { (void)i; return 0; }
void fm1_ble_get_status(struct fm1_ble_status *s) { memset(s, 0, sizeof *s); }
int fm1_ble_get_device(unsigned i, struct fm1_ble_device *d) { (void)i; memset(d, 0, sizeof *d); return -1; }
#else
int fm1_ble_set_role(enum fm1_ble_role r) { ble_on = r == FM1_BLE_CENTRAL; ble_ready = 0; return chance(4) ? -2 : 0; }
int fm1_ble_scan(void) { return 0; }
int fm1_ble_connect(unsigned i) { (void)i; ble_ready = !chance(3); return 0; }
void fm1_ble_get_status(struct fm1_ble_status *s) { memset(s, 0, sizeof *s); s->count = 1; s->state = ble_on ? ble_ready ? FM1_BLE_READY : FM1_BLE_IDLE : FM1_BLE_ADVERTISING; }
int fm1_ble_get_device(unsigned i, struct fm1_ble_device *d) { (void)i; memset(d, 0, sizeof *d); memcpy(d->name, "FM-1_BLE", 9); return 0; }
#endif

#include "../firmware/screen.c"

#define FAIL(...) do { printf("FAIL at %.1f s, seed %u: ", ms_f / 1000, first_seed); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
static uint32_t first_seed;

/* ---- the sound ---- */
static int32_t pcm[256]; static int32_t loudest;
static double now_pulse, pulse_every = 1e9; static int clock_on;
static void midi(void);
static volatile sig_atomic_t in_block;
static void block(void)
{
    in_block = 1;
    vs_render(pcm, 128);
    for (int i = 0; i < 256; ++i) {
        int32_t a = pcm[i] < 0 ? -pcm[i] : pcm[i];
        if (a > 8388608) FAIL("a sample of %d is past 24 bits", (int)pcm[i]);
        if (a > loudest) loudest = a;
    }
    ms_f += 128 / 44.1; now_ms = (uint32_t)ms_f;
    midi();
    in_block = 0;
}
static void irq(int sig) { (void)sig; const uint32_t s = seed; if (!in_block) block(); seed ^= s << 1 | 1u; if (!seed) seed = 1; }

/* ---- what comes over the cable ---- */
static void send3(unsigned a, unsigned b, unsigned c) { const uint8_t m[3] = { (uint8_t)a, (uint8_t)b, (uint8_t)c }; vs_device_midi(m, a >= 0xf8 ? 1 : (a & 0xf0) == 0xc0 ? 2 : 3); }
static int quiet_midi;
static double lost_until;
static void midi(void)
{
    if (quiet_midi) return;
#ifdef IKLWA
    if (midi_log) {                                       /* CUdGEL's own night, with the radio dropping out now and then */
        if (chance(20000)) lost_until = ms_f + pick(8000);
        while (midi_at >= 0 && midi_at <= ms_f) {
            unsigned b[3] = { 0, 0, 0 }; double t;
            sscanf(midi_line, "%lf %x %x %x", &t, &b[0], &b[1], &b[2]);
            if (ms_f > lost_until) send3(b[0], b[1], b[2]);
            midi_at = fgets(midi_line, sizeof midi_line, midi_log) ? atof(midi_line) : -1;
        }
        return;
    }
#endif
    if (chance(3000)) { clock_on = !clock_on; pulse_every = 60000.0 / (chance(20) ? 5 + pick(3000) : 40 + pick(210)) / 24; now_pulse = ms_f; if (chance(2)) send3(0xfa, 0, 0); }
    if (clock_on) {
        if (chance(1500)) pulse_every = 60000.0 / (40 + pick(210)) / 24;
        if (chance(1500)) now_pulse += pick(6000);        /* a gap, or late ones all at once */
        if (chance(3000)) now_pulse -= pick(3000);
        for (int k = 0; now_pulse <= ms_f && k < 200; ++k, now_pulse += pulse_every) send3(0xf8, 0, 0);
    }
    if (chance(1000)) send3(0xfa + pick(3), 0, 0);
    if (chance(400)) send3(0xc0 + pick(16), pick(128), 0);
    if (chance(100)) send3(0x90 + pick(16), pick(128), pick(128));
    if (chance(100)) send3(0x80 + pick(16), pick(128), 0);
    if (chance(300)) send3(0x99, 36 + pick(8), pick(128));
    if (chance(300)) send3(0xe0 + pick(16), pick(128), pick(128));
    if (chance(300)) send3(0xb9, 102 + pick(10), pick(2) * 127);
    if (chance(300)) { uint8_t m[4]; for (int i = 0; i < 4; ++i) m[i] = (uint8_t)rnd(); vs_device_midi(m, pick(5)); }
    if (chance(2000)) usb_full = pick(300);
}

/* ---- the hands ---- */
static const uint8_t white[16] = { 0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26 }, black[11] = { 1,3,5,8,10,13,15,17,20,22,25 };
static uint32_t key_up[27], button_up[14];                /* when it lifts, 0: not down */
static void hands(void)
{
    const unsigned mood = now_ms / 20000 % 5;             /* calm, busy, pages, files, everything */
    for (int i = 0; i < 27; ++i) if (key_up[i] && now_ms >= key_up[i]) key_up[i] = 0;
    for (int i = 0; i < 14; ++i) if (button_up[i] && now_ms >= button_up[i]) button_up[i] = 0;
    const unsigned often = mood == 0 ? 60 : mood == 4 ? 3 : 12;
    if (chance(often)) button_up[pick(14)] = now_ms + (chance(3) ? pick(3000) : 20 + pick(200));
    if (chance(often)) key_up[white[mood == 3 ? pick(4) : pick(16)]] = now_ms + (chance(4) ? pick(3000) : 20 + pick(150));
    if (chance(often)) key_up[black[pick(11)]] = now_ms + (chance(3) ? pick(4000) : 20 + pick(150));
    if (!vs_running() && chance(200)) button_up[VS_B_PLAY] = now_ms + 60;
    if (mood == 3 && chance(30)) button_up[VS_B_SAVE] = now_ms + 60;
    if (mood == 3 && chance(40)) button_up[VS_B_EDIT] = now_ms + 900;     /* with SAVE: new projects */
    if (chance(often)) { int e = (int)pick(7), d = 1 + (int)pick(chance(4) ? 40 : 3); panel.encoders[e] = (int16_t)(chance(2) ? d : -d); }
    if (chance(500)) memset(key_up, 0, sizeof key_up), memset(button_up, 0, sizeof button_up);
    panel.keys = panel.buttons = 0;
    for (int i = 0; i < 27; ++i) if (key_up[i]) panel.keys |= 1u << i;
    for (int i = 0; i < 14; ++i) if (button_up[i]) panel.buttons |= 1u << i;
    panel.knob = (uint16_t)pick(1024); panel.battery = (uint16_t)pick(1024);
}
static void turn(void)
{
    groove_screen_control();
    if (!vs_state_valid(vs_state())) FAIL("the project can no longer be saved and loaded");
    for (int n = 1 + (int)pick(4); n; --n) block();
}
static void let_go(void) { memset(key_up, 0, sizeof key_up); memset(button_up, 0, sizeof button_up); memset(&panel, 0, sizeof panel); }

int main(int argc, char **argv)
{
    first_seed = seed = argc > 1 ? (uint32_t)atoi(argv[1]) : 1; if (!seed) seed = 1;
    for (int i = 0; i < 20; ++i) rnd();
    const double minutes = argc > 2 ? atof(argv[2]) : 3;
#ifdef IKLWA
    if (argc > 3) { midi_log = fopen(argv[3], "r"); if (midi_log && fgets(midi_line, sizeof midi_line, midi_log)) midi_at = atof(midi_line); }
#else
    if (argc > 3) midi_log = fopen(argv[3], "w");
#endif
    static struct vs_state last, slot_was, copy;
    memset(part, 0xff, sizeof part);
    ms_f = 1000; now_ms = (uint32_t)ms_f;
    groove_screen_init();
    if (getenv("IRQ")) { signal(SIGALRM, irq); const struct itimerval every = { { 0, 150 }, { 0, 150 } }; setitimer(ITIMER_REAL, &every, 0); }
    unsigned cuts = 0, saves = 0, stops = 0; double next_event = 15000;
    while (ms_f < minutes * 60000) {
        hands(); turn();
        if (ms_f < next_event) continue;
        next_event = ms_f + 5000 + pick(20000);
        switch (pick(3)) {
        case 0: {                                         /* a save comes back exactly */
            if (storage_save()) FAIL("save");
            last = save_buffer; ++saves;
            groove_screen_init();
            copy = *vs_state();
            if (memcmp(&copy, &last, sizeof last)) FAIL("a save came back different");
            break;
        }
        case 1: {                                         /* the power goes during a save to a slot */
            const unsigned s = pick(VS_SLOTS);
            if (project_save(s)) FAIL("save to a slot");
            for (int i = 0; i < 300; ++i) { hands(); turn(); }
            struct vs_header h; const int had = !record_read(VS_PROJ_BASE + s * VS_SLOT_BYTES, VS_PMAGIC, &h, &save_buffer);
            slot_was = save_buffer;
            cut = (int)pick(16); int r = project_save(s); last = save_buffer; ++cuts;
            const int died = cut == 0 && r; cut = -1;
            groove_screen_init();
            copy = *vs_state();
            const int work_new = !memcmp(&copy, &last, sizeof copy);
            const int slot_ok = !record_read(VS_PROJ_BASE + s * VS_SLOT_BYTES, VS_PMAGIC, &h, &save_buffer);
            const int slot_old = slot_ok && !memcmp(&save_buffer, &slot_was, sizeof copy), slot_new = slot_ok && !memcmp(&save_buffer, &last, sizeof copy);
            if (!died && (!work_new || !slot_new)) FAIL("a whole save is not there");
            if (died && !work_new && had && !slot_old) FAIL("power cut: the slot is gone, and so is what was being saved");
            break;
        }
        default: {                                        /* STOP, hands off: it dies away; STOP again: silence */
            let_go(); quiet_midi = 1; ++stops;
            for (int i = 0; i < 40; ++i) turn();
            vs_transport(0);
            for (int i = 0; i < 9000; ++i) block();       /* 26 s */
            groove_screen_control();
            loudest = 0; for (int i = 0; i < 300; ++i) block();
            if (vs_running()) FAIL("runs after STOP");
            if (loudest > 84000) FAIL("26 s after STOP it still sounds: %d", (int)loudest);
            vs_transport(0); for (int i = 0; i < 300; ++i) block();
            loudest = 0; for (int i = 0; i < 300; ++i) block();
            if (loudest > 100) FAIL("STOP twice, and it still sounds: %d", (int)loudest);
            quiet_midi = 0; now_pulse = ms_f;
        } }
    }
    printf("stress: seed %u, %.0f minutes, %u saves, %u power cuts, %u stops: all checks passed\n", first_seed, minutes, saves, cuts, stops);
    return 0;
}
