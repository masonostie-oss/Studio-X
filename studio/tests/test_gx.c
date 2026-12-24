/* The stand-in DSi on its own, with a tiny "game" that draws one thing a step: what the hardware keeps and drops, its
 * limits, texture memory, the counted heap, timers and sound. SPDX-License-Identifier: MIT */
#define _GNU_SOURCE
#include "../nds/sx_int.h"
#include "../nds/sx_heap.h"
#undef main
#undef malloc
#undef free
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

const char sx_game_name[] = "test", sx_game_version[] = "0";
int sx_game_meter(int i, SxMeter *m) { (void)i; (void)m; return 0; }
int sx_game_tex_count(void) { return 0; }
int sx_game_tex_get(int i, SxTex *t) { (void)i; (void)t; return 0; }
const SxGame *sx_game(void);

static void (*scene)(void);
static int fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); fails++; } } while (0)

int sx_game_main(int argc, char **argv);
int sx_game_main(int argc, char **argv)
{
    (void)argc; (void)argv;
    videoSetMode(MODE_5_3D);
    REG_BG0CNT = 1;
    glInit();
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    for (;;) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspectivef32(degreesToAngle(70), inttof32(4) / 3, 154, inttof32(20));
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK);
        glBindTexture(0, 0);
        glClearColor(0, 0, 0, 31);
        if (scene) scene();
        glFlush(0);
        swiWaitForVBlank();
    }
}

/* a square facing the eye, half as wide and high as r, d ahead (4096 = 1), counter-clockwise unless back */
static void square(int x, int y, int r, int d, int back)
{
    glBegin(GL_QUADS);
    glVertex3v16((v16)(x - r), (v16)(y - r), (v16)-d);
    if (!back) glVertex3v16((v16)(x + r), (v16)(y - r), (v16)-d);
    else glVertex3v16((v16)(x - r), (v16)(y + r), (v16)-d);
    glVertex3v16((v16)(x + r), (v16)(y + r), (v16)-d);
    if (!back) glVertex3v16((v16)(x - r), (v16)(y + r), (v16)-d);
    else glVertex3v16((v16)(x + r), (v16)(y - r), (v16)-d);
}
static void s_front(void) { GFX_COLOR = RGB15(31, 0, 0); square(0, 0, 2000, 8000, 0); }
static void s_back(void) { square(0, 0, 2000, 8000, 1); }
static void s_off(void) { glTranslatef32(200000, 0, 0); square(0, 0, 2000, 8000, 0); }
static void s_edge(void) { glRotateYi(0); square(8000, 0, 4000, 8000, 0); }
static void s_far(void) { glTranslatef32(0, 0, -inttof32(30)); square(0, 0, 2000, 8000, 0); }
static void s_many(void) { int i; for (i = 0; i < 1600; i++) square(0, 0, 100, 8000, 0); }
static void s_tris(void)
{
    int i;
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 2100; i++) { glVertex3v16(0, 0, -8000); glVertex3v16(900, 0, -8000); glVertex3v16(0, 900, -8000); }
}
static void s_strip(void)
{
    int i;
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i < 6; i++) { glVertex3v16((v16)(i * 500), 1000, -8000); glVertex3v16((v16)(i * 500), 0, -8000); }
}
static void s_depth(void)                     /* the near one wins whichever comes first */
{
    GFX_COLOR = RGB15(0, 31, 0); square(0, 0, 1000, 6000, 0);
    GFX_COLOR = RGB15(0, 0, 31); square(0, 0, 3000, 9000, 0);
}
static void s_blend(void)
{
    GFX_COLOR = RGB15(31, 0, 0); square(0, 0, 3000, 9000, 0);
    glPolyFmt(POLY_ALPHA(15) | POLY_CULL_BACK | POLY_ID(3));
    GFX_COLOR = RGB15(0, 0, 31);
    square(0, 0, 2000, 8000, 0);
    square(0, 0, 2000, 7000, 0);               /* the same number: never blended twice */
}
static int tid[4];
static void s_tex16(void)                     /* 16 colours, colour 0 see-through: left half clear, right half green */
{
    static uint8_t raw[128];
    static const uint16_t col[16] = { 0x7FFF, RGB15(0, 31, 0) };
    int i;
    if (!tid[0]) {
        for (i = 0; i < 128; i++) raw[i] = i % 8 >= 4 ? 0x11 : 0;
        glGenTextures(1, tid);
        glBindTexture(0, tid[0]);
        CHECK(glTexImage2D(0, 0, GL_RGB16, TEXTURE_SIZE_16, TEXTURE_SIZE_16, 0, TEXGEN_TEXCOORD | GL_TEXTURE_COLOR0_TRANSPARENT, raw));
        CHECK(glColorTableEXT(0, 0, 16, 0, 0, col));
    }
    glBindTexture(0, tid[0]);
    GFX_COLOR = RGB15(31, 31, 31);
    glBegin(GL_QUADS);
    glTexCoord2t16(0, 256); glVertex3v16(-2000, -2000, -8000);
    glTexCoord2t16(256, 256); glVertex3v16(2000, -2000, -8000);
    glTexCoord2t16(256, 0); glVertex3v16(2000, 2000, -8000);
    glTexCoord2t16(0, 0); glVertex3v16(-2000, 2000, -8000);
}

int main(void)
{
    const SxGame *g = sx_game();
    const SxStats *s = g->stats;
    SxInput in = { 0, 0, 0 };
    void *io = mmap((void *)0x04000000, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    const uint16_t *mid = g->top + 96 * SX_W + 128;
    int i, x, n;
    int id[600];
#define RUN(f) (scene = (f), g->step(&in))
    CHECK(io == (void *)0x04000000 && g->start("sd/", 1, io));

    RUN(s_front); CHECK(s->sent == 1 && s->polys == 1 && s->verts == 4);
    CHECK(*mid == (0x8000 | 31) && g->top[0] == 0x8000);
    for (x = n = 0; x < SX_W; x++) n += g->top[96 * SX_W + x] != 0x8000;
    CHECK(n >= 65 && n <= 71);                          /* 2000 / 8000 / tan 35 * 3/4 * 256 = 68.5 across */
    RUN(s_back);  CHECK(s->sent == 1 && s->polys == 0 && s->verts == 0 && *mid == 0x8000);
    RUN(s_off);   CHECK(s->sent == 1 && s->polys == 0);
    RUN(s_edge);  CHECK(s->polys == 1 && s->verts == 4 && g->top[96 * SX_W + 255] != 0x8000 && *mid == 0x8000);
    RUN(s_far);   CHECK(s->polys == 0);
    RUN(s_many);  CHECK(s->sent == 1600 && s->polys == 1536 && s->verts == SX_VERT_MAX && s->lost == 64);
    RUN(s_tris);  CHECK(s->sent == 2100 && s->polys == SX_POLY_MAX && s->verts == SX_POLY_MAX * 3 && s->lost == 52);
    RUN(s_strip); CHECK(s->polys == 5 && s->verts == 12);   /* 4, then 2 more a square */
    RUN(s_depth); CHECK(*mid == (0x8000 | 31 << 5));
    RUN(s_blend); CHECK((*mid & 31) == 15 && (*mid >> 10 & 31) == 15 && !(*mid >> 5 & 31));

    /* texture memory: two banks apart are two places of 128 KB, and what doesn't fit is refused, as in libnds */
    sx_vram(0, VRAM_A_TEXTURE);
    CHECK(s->tex_max == 128 * 1024 && s->pal_max == 0);
    sx_vram(5, VRAM_F_TEX_PALETTE);
    CHECK(s->pal_max == 16 * 1024);
    RUN(s_tex16);
    CHECK(s->tex_used == 128 && s->pal_used == 32 && mid[-10] == 0x8000 && mid[10] == (0x8000 | 31 << 5));
    CHECK(glGenTextures(600, id));
    for (i = n = 0; i < 600; i++) { glBindTexture(0, id[i]); n += glTexImage2D(0, 0, GL_RGBA, 1, 1, 0, 0, NULL); }
    CHECK(n == 255 && s->tex_used == 128 + 255 * 512);
    sx_vram(3, VRAM_D_TEXTURE_SLOT1);
    glBindTexture(0, id[599]);
    CHECK(glTexImage2D(0, 0, GL_RGBA, TEXTURE_SIZE_256, TEXTURE_SIZE_256, 0, 0, NULL) && s->tex_used == 128 + 255 * 512 + 0x20000);
    CHECK(glDeleteTextures(600, id) && s->tex_used == 128);

    /* the heap runs out where the DSi's does */
    {
        void *a = sx_malloc(10u << 20), *b = sx_malloc(10u << 20);
        CHECK(a && !b && s->heap_refused == 10u << 20 && s->heap >= 10u << 20);
        sx_free(a);
        CHECK(s->heap == 0 && s->heap_peak >= 10u << 20);
    }

    /* timers 2 and 3 as Voxel X's sound counts with them, and a looping sound heard at its own speed */
    {
        static int16_t ring[1024], out[8192];
        int up = 0;
        TIMER_CR(2) = TIMER_CR(3) = 0;
        TIMER_DATA(2) = (uint16_t)(65536 - 2048);
        TIMER_DATA(3) = 0;
        TIMER_CR(3) = TIMER_ENABLE | TIMER_CASCADE;
        TIMER_CR(2) = TIMER_ENABLE | TIMER_DIV_1;
        for (i = 0; i < 1024; i++) ring[i] = i < 512 ? 8000 : -8000;
        CHECK(soundPlaySample(ring, SoundFormat_16Bit, sizeof(ring), 16384, 127, 64, true, 0) >= 0);
        for (i = 0; i < 10; i++) g->step(&in);
        CHECK(TIMER_DATA(3) == 2735);                    /* 560,190 cycles a frame, 2,048 a sample */
        g->audio(out, 4096);
        for (i = 1; i < 4096; i++) up += out[i] > 0 && out[i - 1] <= 0;
        CHECK(up >= 1 && up <= 3);                       /* 1,024 samples at 16 kHz take 2,050 at 32 kHz */
    }

    CHECK(sinLerp(8192) == 4096 && cosLerp(0) == 4096 && sinLerp(-8192) == -4096 && tanLerp(4096) == 4096);
    CHECK(!s->unsupported);
    g->stop();
    printf("stand-in DSi: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
