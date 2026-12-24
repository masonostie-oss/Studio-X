/* Runs the app's screens with a real game library and no window.
 *   test_studio game.so            checks
 *   test_studio game.so folder     the same, and leaves pictures of the screens there
 * SPDX-License-Identifier: MIT */
#include "../app/studio.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static Studio st;
static uint16_t px[STUDIO_W * STUDIO_H];
static OwCanvas cv = { px, STUDIO_W, STUDIO_H };
static StudioInput in;
static const char *shots;
static int fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); fails++; } } while (0)

static void frames(int n) { while (n-- > 0) studio_frame(&st, &in, &cv); }
static void press(uint32_t k, int n) { in.keys = k; frames(n); in.keys = 0; frames(3); }
static void tap(int x, int y)
{
    in.ptr_down = in.ptr_moved = 1; in.ptr_x = x; in.ptr_y = y;
    frames(3);
    in.ptr_down = 0;
    frames(3);
    in.ptr_moved = 0;
}
static void touch(int x, int y) { tap(SCREEN_X + x, BOTTOM_Y + y); }
static void shot(const char *name)
{
    char path[512];
    FILE *f;
    int i;
    if (!shots) return;
    snprintf(path, sizeof(path), "%s/%s.ppm", shots, name);
    if (!(f = fopen(path, "wb"))) return;
    fprintf(f, "P6 %d %d 255\n", STUDIO_W, STUDIO_H);
    for (i = 0; i < STUDIO_W * STUDIO_H; i++) {
        fputc((px[i] & 31) * 255 / 31, f); fputc((px[i] >> 5 & 31) * 255 / 31, f); fputc((px[i] >> 10 & 31) * 255 / 31, f);
    }
    fclose(f);
}
static const StudioBar *bar(const char *name)
{
    int i;
    for (i = 0; i < st.nbar; i++) if (!strcmp(st.bar[i].name, name)) return &st.bar[i];
    return NULL;
}

static void colours16(void)
{
    uint16_t a[256], b[256];
    int i, ch, n;
    for (i = 0; i < 256; i++) a[i] = OW_RGB(i % 16, 5, 9);
    n = studio_to16(a, 256, b, &ch);
    CHECK(n == 16 && ch == 0 && !memcmp(a, b, sizeof(a)));       /* 16 fit as they are */
    a[7] = 0;
    n = studio_to16(a, 256, b, &ch);
    CHECK(n == 17 && ch > 0 && b[7] == 0);                       /* see-through takes one, so two must join */
    for (i = 0; i < 256; i++) a[i] = OW_RGB(i % 32, i / 8, 31 - i % 32);
    studio_to16(a, 256, b, &ch);
    CHECK(studio_to16(b, 256, a, &ch) <= 16);
}

int main(int argc, char **argv)
{
    void *io = mmap((void *)0x04000000, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    char dir[] = "/tmp/studio-test-XXXXXX";
    void *so;
    SxGameFn fn;
    const SxGame *g;
    const StudioBar *b;
    const char *last = "";
    int i, n;

    colours16();
    if (argc < 2) return 1;
    so = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!so) { printf("%s\n", dlerror()); return 1; }
    shots = argc > 2 ? realpath(argv[2], NULL) : NULL;
    CHECK(io == (void *)0x04000000);
    CHECK(mkdtemp(dir) && !chdir(dir) && !mkdir("sd", 0777));
    *(void **)&fn = dlsym(so, "sx_game");
    CHECK(fn != NULL);
    if (fails) return 1;
    g = fn();
    CHECK(g->abi == SX_ABI);
    CHECK(g->start("sd/", 1234, io));
    studio_init(&st);
    st.ngames = 1;
    studio_open(&st, g);
    frames(20);
    shot("1-title");
    CHECK(!g->stats->fatal && !g->stats->unsupported);
    CHECK(g->stats->tex_used > 0 && g->stats->tex_used <= g->stats->tex_max);
    CHECK(g->stats->heap > 1024 * 1024 && g->stats->prog > 1024 * 1024);
    for (n = i = 0; i < SX_W * SX_H; i++) n += g->bottom[i] != 0x8000;
    CHECK(n > 1000);

    /* into a new world with the d-pad and A alone, trying buttons in a fixed shuffle (B backs out of a dead end),
     * so a new menu layout doesn't matter */
    for (i = 0; i < 300 && !(g->stats->polys > 100); i++) {
        static uint32_t r = 7;
        r = r * 1103515245u + 12345u;
        for (n = (int)(r >> 16 & 7); n > 0; n--) press(SX_DOWN, 2);
        press(r >> 20 & 7 ? SX_A : SX_B, 3);
        frames(12);
    }
    frames(400);
    shot("2-world");
    CHECK(g->stats->polys > 100 && g->stats->verts >= g->stats->polys * 3 && g->stats->sent >= g->stats->polys);
    CHECK(g->stats->polys <= SX_POLY_MAX && g->stats->verts <= SX_VERT_MAX && !g->stats->lost);
    CHECK((b = bar("Vertices")) && b->used == (uint32_t)g->stats->verts && b->peak >= b->used);
    CHECK(bar("Memory") && bar("Textures") && bar("Polygons") && bar("Ground shapes"));
    for (n = 0, i = 1; i < SX_W * SX_H; i++) n += g->top[i] != g->top[i - 1];
    CHECK(n > 2000);                                             /* a picture, not a flat colour */

    /* look around with the stylus, then walk */
    in.ptr_down = in.ptr_moved = 1;
    for (i = 0; i < 30; i++) { in.ptr_x = SCREEN_X + 60 + i * 3; in.ptr_y = BOTTOM_Y + 100; frames(1); }
    in.ptr_down = 0;
    frames(2);
    press(SX_UP, 240);
    shot("3-walk");
    CHECK(!g->stats->fatal);

    /* pausing holds the game still */
    in.pause = 1; frames(1); in.pause = 0;
    n = (int)g->stats->frames;
    frames(5);
    CHECK((int)g->stats->frames == n);
    in.pause = 1; frames(1); in.pause = 0;
    CHECK((int)g->stats->frames == n + 1);

    /* the texture viewer: what sits in the DSi's memory today is the same picture as the PC's */
    in.tab = 1; frames(1); in.tab = 0;
    frames(2);
    CHECK(st.tab == 1 && st.ntex == g->tex_count() && st.ntex > 100);
    for (n = i = 0; i < st.ntex; i++) n += st.tex[i].t.has_dsi;
    CHECK(n == st.ntex);
    shot("4-textures");
    in.dx = 1; frames(1); in.dx = 0;
    CHECK(st.sel == 1);
    st.show16 = 1;
    for (n = i = 0; i < st.ntex; i++) { n += st.tex[i].changed > 0; if (st.tex[i].changed > st.tex[st.sel].changed) st.sel = i; }
    printf("16 colours would change %d of %d pictures, %s the most (%d of 256 pixels); %u KB now, %u KB then\n", n, st.ntex,
           st.tex[st.sel].t.name, st.tex[st.sel].changed, (unsigned)(st.dsi_total / 1024), (unsigned)(st.dsi16_total / 1024));
    frames(1);
    shot("5-textures-16");
    CHECK(st.dsi16_total < st.dsi_total);

    /* sound comes out */
    in.tab = 1; frames(1); in.tab = 0;
    {
        static int16_t a[4096];
        press(SX_START, 3);
        touch(128, 60);
        frames(12);
        g->audio(a, 4096);
    }
    CHECK(ow_text_clipped(&last) == 0 && studio_ran_off() == 0);
    if (ow_text_clipped(NULL)) printf("clipped: %s\n", last);
    /* closing the lid is how the app asks a game to save */
    press(SX_LID, 2);
    g->stop();
    printf("studio: %s %s, %u frames, busiest frame %u vertices, memory %u KB, textures %u of %u KB: %s\n", g->name, g->version,
           (unsigned)g->stats->frames, (unsigned)st.peak[3], (unsigned)((g->stats->prog + g->stats->heap_peak) / 1024),
           (unsigned)(g->stats->tex_used / 1024), (unsigned)(g->stats->tex_max / 1024), fails ? "FAILED" : "ok");
    return fails != 0;
}
