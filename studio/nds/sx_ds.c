/* The stand-in DSi, all but 3D: start and stop, the vblank, clocks and timers, buttons, screens, video memory, sound,
 * the counted heap, and ow-core's ow_nds.h. The game runs on a fiber of its own: swiWaitForVBlank hands back to the
 * app, and sx_step hands over to the game again. Nothing here reads the PC's clock, so the same buttons give the same
 * pictures and the same numbers on every PC. SPDX-License-Identifier: MIT */
#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include "sx_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "plat/ow_nds.h"                      /* the game's own copy of ow-core */
#include "../../ow-core/ow_font.h"            /* Studio-X's */
#ifdef _WIN32
#include <windows.h>
#else
#include <ucontext.h>
#endif

#define BUS_HZ 33513982u
#define FRAME_CYCLES 560190u                  /* bus cycles in a frame: 59.8261 frames a second */
#define STACK_BYTES (1024 * 1024)

SxStats sx_stats;
unsigned sx_tex_banks, sx_pal_banks;
int sx_game_main(int argc, char **argv);

static struct {
    int running;
    char sd[8];
    uint32_t seed;
    void (*vblank)(void);
    uint64_t clock;                           /* bus cycles since the start */
    SxInput in;
    uint32_t held, down, up;
    /* screens */
    uint32_t mode, mode_sub;
    uint16_t *bg, *bg_sub;                    /* 256 x 256 each */
    int bg_on, bg_sub_on, bg_pri;
    int gx_on_bottom;
    uint16_t *line3d;
} S;
static uint16_t top[SX_W * SX_H], bottom[SX_W * SX_H];

void sx_unsupported(const char *what) { if (!sx_stats.unsupported) sx_stats.unsupported = what; }

/* ---------------------------------------------------------------- the game's fiber */
#ifdef _WIN32
static LPVOID host_fiber, game_fiber;
static VOID CALLBACK game_entry(LPVOID p)
{
    (void)p;
    sx_game_main(0, NULL);
    sx_stats.fatal = "The game ended.";
    for (;;) SwitchToFiber(host_fiber);
}
static int fiber_start(void)
{
    host_fiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber(NULL);
    game_fiber = host_fiber ? CreateFiber(STACK_BYTES, game_entry, NULL) : NULL;
    return game_fiber != NULL;
}
static void fiber_run(void) { SwitchToFiber(game_fiber); }
static void fiber_yield(void) { SwitchToFiber(host_fiber); }
static void fiber_stop(void) { if (game_fiber) DeleteFiber(game_fiber); game_fiber = NULL; }
#else
static ucontext_t host_ctx, game_ctx;
static void *game_stack;
static void game_entry(void)
{
    sx_game_main(0, NULL);
    sx_stats.fatal = "The game ended.";
    for (;;) swapcontext(&game_ctx, &host_ctx);
}
static int fiber_start(void)
{
    game_stack = malloc(STACK_BYTES);
    if (!game_stack || getcontext(&game_ctx)) return 0;
    game_ctx.uc_stack.ss_sp = game_stack;
    game_ctx.uc_stack.ss_size = STACK_BYTES;
    game_ctx.uc_link = NULL;
    makecontext(&game_ctx, game_entry, 0);
    return 1;
}
static void fiber_run(void) { swapcontext(&host_ctx, &game_ctx); }
static void fiber_yield(void) { swapcontext(&game_ctx, &host_ctx); }
static void fiber_stop(void) { free(game_stack); game_stack = NULL; }
#endif

/* ---------------------------------------------------------------- the heap: counted, and it runs out where the DSi's does */
typedef struct { uint32_t n, magic; uint32_t pad[2]; } Head;   /* 16 bytes, so blocks stay aligned */
#define HEAD_MAGIC 0x53585850u
#define HEAP_COST(n) (((n) + 7u) / 8u * 8u + 8u)               /* about what newlib's malloc takes for n bytes */

void *sx_malloc(size_t n)
{
    uint32_t cost = (uint32_t)HEAP_COST(n);
    Head *h;
    if (n > SX_RAM_MAX || sx_stats.prog + sx_stats.heap + cost > SX_RAM_MAX || !(h = (Head *)malloc(sizeof(Head) + n))) {
        sx_stats.heap_refused = n > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)n;
        return NULL;
    }
    h->n = (uint32_t)n;
    h->magic = HEAD_MAGIC;
    sx_stats.heap += cost;
    if (sx_stats.heap > sx_stats.heap_peak) sx_stats.heap_peak = sx_stats.heap;
    if (n > sx_stats.heap_big) sx_stats.heap_big = (uint32_t)n;
    return h + 1;
}
void sx_free(void *p)
{
    Head *h = (Head *)p - 1;
    if (!p) return;
    if (h->magic != HEAD_MAGIC) { free(p); return; }           /* made by the C library itself, not by the game */
    sx_stats.heap -= HEAP_COST(h->n);
    h->magic = 0;
    free(h);
}
void *sx_calloc(size_t n, size_t m)
{
    void *p = m && n > SX_RAM_MAX / m ? sx_malloc((size_t)SX_RAM_MAX + 1) : sx_malloc(n * m);
    if (p) memset(p, 0, n * m);
    return p;
}
void *sx_realloc(void *p, size_t n)
{
    void *q;
    if (!p) return sx_malloc(n);
    if (!n) { sx_free(p); return NULL; }
    if (!(q = sx_malloc(n))) return NULL;
    memcpy(q, p, ((Head *)p - 1)->n < n ? ((Head *)p - 1)->n : n);
    sx_free(p);
    return q;
}

/* ---------------------------------------------------------------- system */
bool isDSiMode(void) { return true; }
void defaultExceptionHandler(void) {}
bool setCpuClock(bool fast) { (void)fast; return true; }
void cpuStartTiming(int timer) { (void)timer; }
/* each look at the clock counts as a millisecond of work, so a game that works "until its time is up" does a steady
 * amount a frame whatever PC this is. It is not the DSi's speed, which the app can't know */
uint32_t cpuGetTiming(void) { S.clock += BUS_HZ / 1000; return (uint32_t)S.clock; }
void irqSet(uint32_t irq, void (*fn)(void)) { if (irq & IRQ_VBLANK) S.vblank = fn; }
void irqEnable(uint32_t irq) { (void)irq; }
void lcdMainOnTop(void) { S.gx_on_bottom = 0; }
void lcdMainOnBottom(void) { S.gx_on_bottom = 1; }
void DC_FlushRange(const void *p, uint32_t n) { (void)p; (void)n; }
void DC_FlushAll(void) {}
void dmaCopy(const void *s, void *d, uint32_t n) { memcpy(d, s, n); }
void dmaCopyHalfWords(uint8_t ch, const void *s, void *d, uint32_t n) { (void)ch; memcpy(d, s, n); }
void dmaCopyWords(uint8_t ch, const void *s, void *d, uint32_t n) { (void)ch; memcpy(d, s, n); }
void dmaFillHalfWords(uint16_t v, void *d, uint32_t n) { uint16_t *p = (uint16_t *)d; for (n /= 2; n; n--) *p++ = v; }
void dmaFillWords(uint32_t v, void *d, uint32_t n) { uint32_t *p = (uint32_t *)d; for (n /= 4; n; n--) *p++ = v; }
bool fatInitDefault(void);
bool fatInitDefault(void) { return true; }

static int16_t sin_tab[513];
static int32_t tan_tab[513];
static double sine(double x)                  /* our own, so every PC gets the same table */
{
    double t = x, s = x;
    int k;
    for (k = 1; k < 12; k++) { t = -t * x * x / ((2 * k) * (2 * k + 1)); s += t; }
    return s;
}
static void tables(void)
{
    const double pi = 3.14159265358979323846;
    int i;
    for (i = 0; i <= 512; i++) {
        double a = i * 2 * pi / 512, s, c, t;
        if (a > pi) a -= 2 * pi;
        s = sine(a);
        a += pi / 2;
        if (a > pi) a -= 2 * pi;
        c = sine(a);
        sin_tab[i] = (int16_t)(s * 4096 + (s < 0 ? -0.5 : 0.5));
        t = c > -1e-9 && c < 1e-9 ? 1e5 : s / c;
        tan_tab[i] = (int32_t)(t * 4096 + (t < 0 ? -0.5 : 0.5));
    }
}
int16_t sinLerp(int16_t a)
{
    int i = ((uint16_t)a >> 6) & 511;
    return (int16_t)(sin_tab[i] + (((sin_tab[i + 1] - sin_tab[i]) * (a & 63)) >> 6));
}
int16_t cosLerp(int16_t a) { return sinLerp((int16_t)(a + 8192)); }
int32_t tanLerp(int16_t a)
{
    int i = ((uint16_t)a >> 6) & 511;
    return tan_tab[i] + (int32_t)(((int64_t)(tan_tab[i + 1] - tan_tab[i]) * (a & 63)) >> 6);
}

/* ---------------------------------------------------------------- buttons */
void scanKeys(void)
{
    uint32_t was = S.held;
    S.held = S.in.keys;
    S.down = S.held & ~was;
    S.up = was & ~S.held;
}
uint32_t keysHeld(void) { return S.held; }
uint32_t keysDown(void) { return S.down; }
uint32_t keysUp(void) { return S.up; }
void touchRead(touchPosition *t)
{
    memset(t, 0, sizeof(*t));
    t->px = (uint16_t)S.in.touch_x;
    t->py = (uint16_t)S.in.touch_y;
    t->rawx = (uint16_t)(t->px * 16);
    t->rawy = (uint16_t)(t->py * 21);
}

/* ---------------------------------------------------------------- screens: 3D on the main engine, and one 16-bit bitmap a side */
void videoSetMode(uint32_t mode) { S.mode = mode; }
void videoSetModeSub(uint32_t mode) { S.mode_sub = mode; }
void sx_vram(int bank, int mode)
{
    int tex = (mode & 7) == 3;
    if (bank < 4) {
        sx_tex_banks = (sx_tex_banks & ~(1u << bank)) | (tex ? 1u << bank : 0);
        sx_stats.tex_max = 0;
        for (bank = 0; bank < 4; bank++) if (sx_tex_banks >> bank & 1) sx_stats.tex_max += 128 * 1024;
    } else {
        sx_pal_banks = (sx_pal_banks & ~(1u << (bank - 4))) | (tex ? 1u << (bank - 4) : 0);
        sx_stats.pal_max = (sx_pal_banks & 1 ? 64 * 1024 : 0) + (sx_pal_banks & 2 ? 16 * 1024 : 0) + (sx_pal_banks & 4 ? 16 * 1024 : 0);
    }
}
static int bitmap_ok(int layer, BgType type, BgSize size, int map)
{
    if (type == BgType_Bmp16 && size == BgSize_B16_256x256 && (layer == 2 || layer == 3) && !map) return 1;
    sx_unsupported("a background that isn't a 256 x 256 16-bit bitmap");
    return 0;
}
int bgInit(int layer, BgType type, BgSize size, int map, int tile)
{
    (void)tile;
    if (!bitmap_ok(layer, type, size, map)) return -1;
    S.bg_on = 1;
    S.bg_pri = layer;
    return layer;
}
int bgInitSub(int layer, BgType type, BgSize size, int map, int tile)
{
    (void)tile;
    if (!bitmap_ok(layer, type, size, map)) return -1;
    S.bg_sub_on = 1;
    return layer + 4;
}
uint16_t *bgGetGfxPtr(int id) { return id >= 4 ? S.bg_sub : S.bg; }
void bgSetPriority(int id, unsigned p) { if (id < 4) S.bg_pri = (int)p; }
void bgShow(int id) { if (id >= 4) S.bg_sub_on = 1; else S.bg_on = 1; }
void bgHide(int id) { if (id >= 4) S.bg_sub_on = 0; else S.bg_on = 0; }

static void compose(void)
{
    uint16_t *m = S.gx_on_bottom ? bottom : top, *s = S.gx_on_bottom ? top : bottom;
    int i, d3 = (S.mode & 0x108) == 0x108, over = S.bg_pri < (REG_BG0CNT & 3);   /* a tie goes to layer 0, the 3D */
    if (d3) sx_gx_draw(S.line3d);
    for (i = 0; i < SX_W * SX_H; i++) {
        uint16_t a = d3 ? S.line3d[i] : 0, b = S.bg_on ? S.bg[i] : 0;
        uint16_t v = over ? (b & 0x8000 ? b : a) : (a & 0x8000 ? a : b);
        m[i] = (uint16_t)(v & 0x8000 ? v : 0x8000);
        s[i] = (uint16_t)(S.bg_sub_on && (S.bg_sub[i] & 0x8000) ? S.bg_sub[i] : 0x8000);
    }
}

/* ---------------------------------------------------------------- sound: 16 channels, mixed a frame at a time */
typedef struct { const uint8_t *d; uint32_t n, pos, step, frac; int bits16, loop, vol; } Chan;
static Chan chan[16];
#define OUT_N 8192                            /* samples kept for the app: a quarter second */
static int16_t out_buf[OUT_N];
static uint32_t out_w, out_r, out_frac;

void soundEnable(void) {}
void soundDisable(void) { memset(chan, 0, sizeof(chan)); }
static uint32_t rate_step(uint32_t rate)      /* the DSi's sound clock divides down to a whole timer count */
{
    uint32_t div = rate ? 16777216u / rate : 1024;
    return (uint32_t)(((uint64_t)(BUS_HZ / 2 / (div ? div : 1)) << 16) / SX_AUDIO_RATE);
}
int soundPlaySample(const void *d, SoundFormat f, uint32_t bytes, uint16_t rate, uint8_t vol, uint8_t pan, bool loop, uint16_t lw)
{
    int i;
    (void)pan;
    if (f != SoundFormat_16Bit && f != SoundFormat_8Bit) { sx_unsupported("ADPCM and PSG sound"); return -1; }
    if (lw) sx_unsupported("a sound that loops from its middle");
    for (i = 0; i < 16; i++) if (!chan[i].d) {
        Chan *c = &chan[i];
        c->d = (const uint8_t *)d;
        c->bits16 = f == SoundFormat_16Bit;
        c->n = c->bits16 ? bytes / 2 : bytes;
        c->pos = c->frac = 0;
        c->step = rate_step(rate);
        c->loop = loop;
        c->vol = vol;
        return i;
    }
    return -1;
}
void soundKill(int id) { if (id >= 0 && id < 16) chan[id].d = NULL; }
void soundSetVolume(int id, uint8_t vol) { if (id >= 0 && id < 16) chan[id].vol = vol; }
void soundSetFreq(int id, uint16_t rate) { if (id >= 0 && id < 16) chan[id].step = rate_step(rate); }

static void sound_frame(void)
{
    uint32_t n;
    out_frac += (uint32_t)((uint64_t)SX_AUDIO_RATE * FRAME_CYCLES * 256 / BUS_HZ);   /* samples in a frame, over 256 */
    n = out_frac >> 8;
    out_frac &= 255;
    while (n--) {
        int32_t v = 0;
        int i;
        for (i = 0; i < 16; i++) {
            Chan *c = &chan[i];
            int s;
            if (!c->d) continue;
            s = c->bits16 ? ((const int16_t *)(const void *)c->d)[c->pos] : (int8_t)c->d[c->pos] * 256;
            v += s * c->vol / 127;
            c->frac += c->step;
            c->pos += c->frac >> 16;
            c->frac &= 65535;
            if (c->pos >= c->n) { if (c->loop && c->n) c->pos %= c->n; else c->d = NULL; }
        }
        if (out_w - out_r >= OUT_N) out_r++;   /* nobody is listening: keep the newest */
        out_buf[out_w++ % OUT_N] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}
static void audio(int16_t *o, int n)
{
    while (out_w - out_r > OUT_N / 2 && out_w - out_r > (uint32_t)n) out_r++;   /* running behind: skip ahead */
    for (; n > 0; n--) *o++ = out_r != out_w ? out_buf[out_r++ % OUT_N] : 0;
}

/* ---------------------------------------------------------------- timers: they move once a frame */
static uint16_t t_reload[4];
static uint8_t t_on[4];
static uint32_t t_frac[4];
static void timers_frame(void)
{
    static const uint32_t DIV[4] = { 1, 64, 256, 1024 };
    uint32_t over = 0;
    int i;
    for (i = 0; i < 4; i++) {
        uint16_t cr = TIMER_CR(i);
        uint32_t ticks, count, span;
        if (!(cr & TIMER_ENABLE)) { t_on[i] = 0; over = 0; continue; }
        if (!t_on[i]) { t_on[i] = 1; t_reload[i] = TIMER_DATA(i); t_frac[i] = 0; }
        if (cr & TIMER_CASCADE) ticks = over;
        else {
            t_frac[i] += FRAME_CYCLES;
            ticks = t_frac[i] / DIV[cr & 3];
            t_frac[i] %= DIV[cr & 3];
        }
        span = 65536u - t_reload[i];
        count = TIMER_DATA(i) - (uint32_t)t_reload[i] + ticks;
        over = count / span;
        TIMER_DATA(i) = (uint16_t)(t_reload[i] + count % span);
    }
}

/* ---------------------------------------------------------------- the frame */
void swiWaitForVBlank(void)
{
    uint64_t next = (uint64_t)(sx_stats.frames + 1) * FRAME_CYCLES;
    if (S.clock < next) S.clock = next;
    sx_stats.frames++;
    compose();
    sound_frame();
    timers_frame();
    if (S.vblank) S.vblank();
    fiber_yield();
}

/* ---------------------------------------------------------------- ow-core's DSi layer (plat/ow_nds.h) */
static volatile uint32_t vblanks;
static void on_vblank(void) { vblanks++; }
void ow_nds_boot(void) { cpuStartTiming(0); irqSet(IRQ_VBLANK, on_vblank); }
uint32_t ow_nds_vblanks(void) { return vblanks; }
uint32_t ow_nds_ms(void) { return (uint32_t)((uint64_t)vblanks * 10000000u / 598261u); }
unsigned ow_nds_entropy(void)
{
    if (S.seed) return (S.seed + vblanks) * 2654435761u;
    return cpuGetTiming() * 2654435761u ^ (unsigned)time(NULL) ^ vblanks;
}
int ow_nds_storage(char *root, int n)
{
    if (!root || n <= (int)strlen(S.sd)) return 0;
    strcpy(root, S.sd);
    return 1;
}
uint32_t ow_nds_usec(void);                   /* new in ow-core 0.3.0 */
uint32_t ow_nds_usec(void) { return (uint32_t)((uint64_t)cpuGetTiming() * 1000u / 33514u); }

static void say(uint16_t *px, int x, int y, const char *t)
{
    int r, b;
    for (; *t && x < SX_W - 6; t++, x += 6)
        for (r = 0; r < 10; r++) for (b = 0; b < 6; b++)
            if (*t >= 32 && *t < 127 && (OW_FONT6X10[*t - 32][r] & (0x20 >> b))) px[(y + r) * SX_W + x + b] = 0xFFFF;
}
void ow_nds_fatal(const char *title, const char *msg)
{
    static char keep[96];
    int i;
    snprintf(keep, sizeof(keep), "%s", msg);
    sx_stats.fatal = keep;
    soundDisable();
    for (;;) {
        for (i = 0; i < SX_W * SX_H; i++) top[i] = bottom[i] = 0x8000;
        say(bottom, 6, 8, title);
        say(bottom, 6, 28, keep);
        fiber_yield();
    }
}
int ow_nds_lid_shut(uint32_t held)
{
    static int was;
    int shut = (held & KEY_LID) && !was;
    was = !!(held & KEY_LID);
    return shut;
}

/* ---------------------------------------------------------------- the app's side */
#ifndef SX_PROG_BYTES
#define SX_PROG_BYTES 0
#endif
#ifndef SX_PROG_MEASURED
#define SX_PROG_MEASURED 0
#endif
static int sx_start(const char *sd, uint32_t seed, void *io)
{
    if (S.running || (uintptr_t)io != 0x04000000u || strlen(sd) >= sizeof(S.sd)) return 0;
    memset(io, 0, 4096);
    strcpy(S.sd, sd);
    S.seed = seed;
    S.bg = (uint16_t *)calloc(256 * 256, 2);
    S.bg_sub = (uint16_t *)calloc(256 * 256, 2);
    S.line3d = (uint16_t *)calloc(SX_W * SX_H, 2);
    if (!S.bg || !S.bg_sub || !S.line3d) return 0;
    sx_stats.prog = SX_PROG_BYTES;
    sx_stats.prog_measured = SX_PROG_MEASURED;
    tables();
    sx_gx_reset();
    S.running = fiber_start();
    return S.running;
}
static void sx_step(const SxInput *in)
{
    if (!S.running) return;
    S.in = *in;
    if (S.in.touch_x < 0) S.in.touch_x = 0;
    if (S.in.touch_x > SX_W - 1) S.in.touch_x = SX_W - 1;
    if (S.in.touch_y < 0) S.in.touch_y = 0;
    if (S.in.touch_y > SX_H - 1) S.in.touch_y = SX_H - 1;
    fiber_run();
}
static void sx_stop(void) { if (S.running) fiber_stop(); S.running = 0; }

/* the game's own part, in studio/games */
extern const char sx_game_name[], sx_game_version[];
int sx_game_meter(int i, SxMeter *m);
int sx_game_tex_count(void);
int sx_game_tex_get(int i, SxTex *t);

SX_EXPORT const SxGame *sx_game(void);
SX_EXPORT const SxGame *sx_game(void)
{
    static SxGame g;
    g.abi = SX_ABI;
    g.name = sx_game_name;
    g.version = sx_game_version;
    g.start = sx_start;
    g.step = sx_step;
    g.stop = sx_stop;
    g.top = top;
    g.bottom = bottom;
    g.stats = &sx_stats;
    g.audio = audio;
    g.meter = sx_game_meter;
    g.tex_count = sx_game_tex_count;
    g.tex_get = sx_game_tex_get;
    return &g;
}
