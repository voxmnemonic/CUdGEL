/* Host test: the talk between the Magic Maker and IKLwA's She Who Weeps. The
 * cues that go out, and that he says his own half in turn. */
#include <stdio.h>
#include <string.h>
#include "../ui/vs_ui.c"

static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); ++fails; } } while (0)
static struct vs_input in; static uint32_t now = 1; static int32_t pcm[256];
static int link_v; static int f_link(int go) { (void)go; return link_v; }
static int cues[4096]; static uint32_t cue_t[4096]; static int n_cues;
static void ms(int n)
{
    static unsigned f;
    for (int e = (int)now + n; (int)now < e; now += 3) {
        vs_ui_update(&in, now); vs_render(pcm, 128);
        uint32_t ev[16]; unsigned k;
        while ((k = vs_link_peek(ev, 16))) {
            for (unsigned i = 0; i < k; ++i) {
                if ((ev[i] & 0xffffffu) == 0x6ab90bu && n_cues < 4096) { cues[n_cues] = (int)(ev[i] >> 24); cue_t[n_cues++] = now; }
            }
            vs_link_done(k);
        }
        if (now / 90u != f) { f = now / 90u; vs_ui_draw(now); }
    }
}
static void tap(int b) { in.buttons = 1u << b; ms(30); in.buttons = 0; ms(30); }

int main(void)
{
    vs_engine_init();
    static const struct vs_ui_hooks h = { .link = f_link };
    vs_ui_init(&h);
    ms(6000); tap(VS_B_HOME); ms(20000);
    CHECK(!n_cues && !his_talk() && strcmp(home_line(now), "..."), "alone: no cues, his own lines");
    link_v = 1; ms(9000); CHECK(!n_cues && !his_talk(), "waiting: the same");
    vs_link(1); link_v = 2; ms(30);
    CHECK(n_cues == 1 && cues[0] == 0 && home_line(now) == talk_lines[0], "a new link opens with his greeting");
    ms(4500); CHECK(n_cues == 2 && cues[1] == 1 && !strcmp(home_line(now), "..."), "her turn: he listens");
    ui.saved_at = now; CHECK(!strcmp(home_line(now), "IT WILL REMEMBER."), "a save still comes first"); ui.saved_at = 0;
    tap(VS_B_PLAY); ms(1200000);                          /* twenty minutes, playing */
    unsigned heard = 1;
    for (int i = 0; i + 1 < n_cues; i += 2) {
        const int k = cues[i] >> 1;
        CHECK(k < (int)N_TALK && (cues[i] ^ 1) == cues[i + 1], "a line and its answer, one from each");
        CHECK((cues[i] & 1) == (k & 1), "she opens the odd ones");
        CHECK(!i || (k && k != cues[i - 2] >> 1), "never the same twice running, the greeting only once");
        if (k < (int)N_TALK) heard |= 1u << k;
    }
    CHECK(heard == (1u << N_TALK) - 1u, "every exchange comes round");
    for (int i = 1; i < n_cues; ++i) CHECK(cue_t[i] - cue_t[i - 1] >= 4500 && cue_t[i] - cue_t[i - 1] < 4520, "4.5 s apart");
    tap(VS_B_PLAY); ms(125000); int n = n_cues; ms(20000);
    CHECK(n_cues == n && !strcmp(home_line(now), "AWAITING DESCENT"), "asleep: no more cues");
    tap(VS_B_PLAY); ms(100); CHECK(n_cues == n + 1, "awake: they talk on");
    link_v = 0; vs_link(0); ms(100); CHECK(!his_talk(), "off: his own lines");
    link_v = 2; vs_link(1); ms(100); CHECK(cues[n_cues - 1] == 0, "linked again: the greeting again");
    for (unsigned i = 0; i < N_TALK; ++i) CHECK(slen(talk_lines[i]) <= 38, "a line fits its row");
    if (fails) return 1;
    printf("talk: all checks passed (%d cues)\n", n_cues);
    return 0;
}
