/* The README's banners: CUdGEL's own, with his eyes and his lines, drawn by the
 * firmware's code. Writes build/art_<name>.rgba (240x240, the banner in the top 30 rows);
 * tools/doc_screens.sh turns them into docs/art/<name>.png. */
#include <stdio.h>
#include "../ui/vs_ui.c"

static const char *const art[][2] = {
    { "door", "EVERY LOOP IS A DOOR.\nSOME OPEN INWARD." },
    { "wake", "WAKE THE MACHINE." },
    { "keep", "KEEP TIME.\nTIME WILL NOT KEEP YOU." },
    { "remember", "IT WILL REMEMBER." },
    { "answers", "TURN IT UP UNTIL\nTHE ROOM ANSWERS." },
    { "listening", "SOMETHING IN THE\nREVERB IS LISTENING." },
};

int main(void)
{
    vs_engine_init();
    for (unsigned i = 0; i < sizeof art / sizeof art[0]; ++i) {
        const char *s = art[i][1]; char row[2][40] = { "", "" }; int n = 0, k = 0;
        for (; *s; ++s) { if (*s == '\n') { n = 1; k = 0; } else { row[n][k++] = *s; row[n][k] = 0; } }
        vs_gfx_clear(BG);
        vs_gfx_rect(0, 0, VS_W, 30, INK);
        if (n) { vs_gfx_text_bold(8, 6, row[0], BG, 1); vs_gfx_text_bold(8, 17, row[1], BG, 1); }
        else vs_gfx_text_bold(8, 12, row[0], BG, 1);
        banner_eyes(VS_W - 48, 0, 30, 0, 1300u + i * 1130u);
        banner_rot(0, 30, VS_W);
        char path[64]; snprintf(path, sizeof path, "build/art_%s.rgba", art[i][0]);
        FILE *f = fopen(path, "wb");
        if (!f) { perror(path); return 1; }
        uint8_t px[VS_W * 4];
        for (int y = 0; y < VS_H; ++y) { vs_gfx_row_rgba(y, px); fwrite(px, 1, sizeof px, f); }
        fclose(f);
    }
    return 0;
}
