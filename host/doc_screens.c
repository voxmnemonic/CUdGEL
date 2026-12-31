/* Screenshots for docs/HOW-TO-PLAY.md: drives the panel through each page of
 * a fresh project and writes build/doc_<name>.rgba (240x240).
 * tools/doc_screens.sh turns them into docs/screens/<name>.png. */
#include <stdio.h>
#include <string.h>
#include "../engine/vs_engine.h"
#include "../ui/vs_ui.h"
#include "../ui/vs_gfx.h"

static const uint8_t white_keys[16] = { 0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26 };
static const uint8_t black_keys[11] = { 1,3,5,8,10,13,15,17,20,22,25 };
static uint32_t now;
static struct vs_input in;
static int32_t audio[256];

static void tick_ms(unsigned ms)
{
    for (unsigned t = 0; t < ms; t += 3) {
        vs_render(audio, 128); now += 3;
        if (t % 33u == 0) vs_ui_draw(now);
    }
}
static void step(void) { vs_ui_update(&in, now); memset(in.enc, 0, sizeof in.enc); tick_ms(30); }
static void tap(int b) { in.buttons |= 1u << b; step(); in.buttons &= ~(1u << b); step(); }
static void key(uint8_t k) { in.keys |= 1u << k; step(); in.keys &= ~(1u << k); step(); }
static void hold_for(unsigned ms) { for (unsigned t = 0; t < ms; t += 30) step(); }   /* keep reading the panel */
static void knob(int k, int d) { in.enc[2 + k] = (int16_t)d; step(); }
static void save(const char *name)
{
    char path[128]; snprintf(path, sizeof path, "build/doc_%s.rgba", name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    uint8_t row[VS_W * 4];
    for (int y = 0; y < VS_H; ++y) { vs_gfx_row_rgba(y, row); fwrite(row, 1, sizeof row, f); }
    fclose(f);
}

static void shot(const char *name) { vs_ui_draw(now); save(name); }
/* The firmware hub's card, over the HOME page just drawn: the Magic Maker, the
 * name, and who he is bound to. IKLwA's tool draws hers with the same layout. */
static void card(void)
{
    static const uint8_t w[5] = { 0x3C, 0x40, 0x30, 0x40, 0x3C };   /* IKLwA's small w, which this font leaves out */
    vs_gfx_rect(0, 160, VS_W, 80, C_BLACK);
    vs_gfx_rect(0, 162, VS_W, 48, C_RED);
    vs_gfx_text_bold((VS_W - vs_gfx_text_bold_width("CUdGEL", 5)) / 2, 169, "CUdGEL", C_BLACK, 5);
    vs_gfx_text_center(VS_W / 2, 213, "COSMICALLY INTERTWINED", C_RED, 1);     /* tools/doc_screens.sh enlarges these two lines */
    int x = vs_gfx_text(VS_W / 2 - 30, 222, "WITH IKL", C_RED, 1);
    for (int i = 0; i < 5; ++i) for (int b = 0; b < 7; ++b) if (w[i] >> b & 1) vs_gfx_pixel(x + i, 222 + b, C_RED);
    vs_gfx_text(x + 6, 222, "A", C_RED, 1);
    save("card");
}

static struct vs_state slot[VS_SLOTS]; static int used[VS_SLOTS];
static int f_save(void) { return 0; }
static int f_slot_save(unsigned i) { vs_state()->slot = (uint8_t)i; slot[i] = *vs_state(); used[i] = 1; return 0; }
static int f_slot_load(unsigned i) { if (!used[i]) return -1; *vs_state() = slot[i]; vs_engine_apply_all(); return 0; }
static int f_slot_erase(unsigned i) { used[i] = 0; return 0; }
static int f_slot_info(unsigned i, char name[13])
{
    if (!used[i]) { name[0] = 0; return 0; }
    memcpy(name, slot[i].name, 12); name[12] = 0; return 1;
}

static int link_state; static int f_link(int go) { if (go) link_state = 2; return link_state; }

int main(void)
{
    vs_engine_init(); vs_engine_load_stock(VS_IRON); vs_engine_apply_all();
    used[0] = 1; slot[0] = *vs_state();
    used[1] = 1; slot[1] = *vs_state(); memcpy(slot[1].name, "MY FIRST JAM", 12);
    struct vs_ui_hooks h = { f_save, f_slot_save, f_slot_load, f_slot_erase, f_slot_info, f_link };
    vs_ui_init(&h);
    in.knob = 600; in.battery = 630;       /* a nearly full battery */
    step();
    now = 4300; step();

    tap(VS_B_PLAY); tick_ms(2500); shot("grid");

    in.keys |= 1u << white_keys[4]; step();          /* hold step 5, turn K1: a lock */
    knob(0, 6); tick_ms(200); shot("lock");
    in.keys &= ~(1u << white_keys[4]); step(); tick_ms(1500);

    key(black_keys[2]);                              /* PIPE */
    tap(VS_B_ENV); tick_ms(1500); shot("sound");     /* METAL */
    tap(VS_B_ENV); tick_ms(1500); shot("shell");
    tap(VS_B_FX); tap(VS_B_FX); tick_ms(1500); shot("fx");                       /* DELAY */
    tap(VS_B_GLO); tick_ms(1500); shot("global");
    tap(VS_B_GLO); tick_ms(1500); shot("song");
    tap(VS_B_LFO); tick_ms(1500); shot("lfo");
    tap(VS_B_ARP); tick_ms(1500); shot("mixer");
    tap(VS_B_SCL); key(black_keys[3]); knob(1, 3); tick_ms(1500);
    key(white_keys[2]); tick_ms(1300); shot("corrupt");
    key(white_keys[2]); tick_ms(1500);               /* undo */
    tap(VS_B_SCL); tap(VS_B_EDIT); key(black_keys[2]); tick_ms(1500); shot("keys");
    tap(VS_B_EDIT); tap(VS_B_EDIT); tick_ms(1500);   /* keyboard off */
    tap(VS_B_SAVE); knob(0, 1); knob(0, 1); knob(0, 1); knob(0, 1); tick_ms(1500); shot("files");
    tap(VS_B_SEQ); key(black_keys[0]);
    in.keys |= 1u << black_keys[10]; hold_for(400); shot("rupture");
    in.keys &= ~(1u << black_keys[10]); step(); tick_ms(800);
    in.buttons |= 1u << VS_B_FX; step(); in.keys |= 1u << black_keys[1]; step(); in.buttons = 0; hold_for(900); shot("shatter");
    in.keys = 0; step(); tick_ms(800);
    in.buttons |= 1u << VS_B_LFO; hold_for(900); shot("possessed");
    in.buttons &= ~(1u << VS_B_LFO); step(); tick_ms(800);
    tap(VS_B_SEQ);                                   /* SEQ again: the punch-in lane */
    key(black_keys[8]); for (int s = 12; s < 16; ++s) key(white_keys[s]);  /* SWARM on the last beat */
    key(black_keys[9]); key(white_keys[7]); key(white_keys[15]);           /* RELAPSE */
    key(black_keys[10]); key(white_keys[4]); key(white_keys[12]);          /* RUPTURE */
    key(black_keys[9]); tick_ms(1500); shot("punch");
    tap(VS_B_SEQ);
    tap(VS_B_HOME); tick_ms(2000); while (now % 13000u > 6000u) tick_ms(90); shot("home"); card();
    in.buttons |= 1u << VS_B_EDIT; step(); tap(VS_B_GLO);           /* EDIT + GLO: the link */
    in.buttons &= ~(1u << VS_B_EDIT); step();
    tap(VS_B_GLO); tick_ms(2000); shot("link");
    tap(VS_B_HOME); link_state = 1; step(); while (now % 13000u > 6000u) tick_ms(90);
    link_state = 2; step(); tick_ms(900); shot("talk");             /* a new link: his greeting */
    tap(VS_B_FX); tick_ms(300);                      /* back to DELAY, then the other pictures */
    tap(VS_B_FX); tick_ms(1500); shot("reverb"); tap(VS_B_FX); tick_ms(1500); shot("mdirt"); tap(VS_B_FX);
    tap(VS_B_FX); tick_ms(700); shot("shatter_page");
    key(black_keys[0]); for (int i = 0; i < 7; ++i) tap(VS_B_ENV);       /* SHAPE, on to SEND */
    tick_ms(1500); shot("kick_send");
    puts("doc screens written");
    return 0;
}
