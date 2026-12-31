/* The stand-in DSi, all but 3D: the vblank, clocks and timers, buttons, screens, video memory, sound, the counted heap,
 * and ow-core's ow_nds.h. The game runs on a fiber of its own (sx_run.c): swiWaitForVBlank hands back to the app. Nothing
 * here reads the PC's clock, so the same buttons give the same pictures and the same numbers on every PC.
 * SPDX-License-Identifier: MIT */
#include "sx_int.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "plat/ow_nds.h"                      /* the game's own copy of ow-core */
#include "../../ow-core/ow_font.h"            /* Studio-X's */
#define BUS_HZ 33513982u
#define FRAME_CYCLES SX_FRAME_CYCLES

SxStats sx_stats;
unsigned sx_tex_banks, sx_pal_banks;

static struct {
    uint32_t seed;
    void (*vblank)(void);
    uint64_t clock;                           /* bus cycles since the start */
    SxInput in;
    uint32_t held, down, up;
    /* screens */
    uint32_t mode, mode_sub;
    uint8_t *vram[2];                         /* background memory, of the main and the sub engine */
    struct { int kind, pri; uint32_t at; } bg[2][4];    /* layers 2 and 3: 0 none, 1 = 16-bit, 2 = 256 colours; where */
    int gx_on_bottom, bright[2];              /* each engine's own dimmer: -16 black, 16 white */
    uint16_t *line3d;
    int console, con_x, con_y;
    char con[24][33];
    uint8_t *io, regs[SX_IO_BYTES];                  /* the registers, and this game's values while another game runs */
    uint64_t ran_from;
} S;
static uint16_t top[SX_W * SX_H], bottom[SX_W * SX_H];

void sx_unsupported(const char *what) { if (!sx_stats.unsupported) sx_stats.unsupported = what; }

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
/* which: 1 the main engine, 2 the sub one, 3 both */
void setBrightness(int which, int level)
{
    level = level < -16 ? -16 : level > 16 ? 16 : level;
    if (which & 1) S.bright[0] = level;
    if (which & 2) S.bright[1] = level;
}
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

/* ---------------------------------------------------------------- screens: 3D on the main engine's layer 0, and bitmaps on
 * layers 2 and 3 of both, turned and scaled as the registers say */
uint16_t sx_bg_palette[2][256];
void videoSetMode(uint32_t mode) { S.mode = mode; }
void videoSetModeSub(uint32_t mode) { S.mode_sub = mode; }
void videoBgEnable(int n) { S.mode |= 1u << (8 + n); }
void videoBgDisable(int n) { S.mode &= ~(1u << (8 + n)); }
void videoBgEnableSub(int n) { S.mode_sub |= 1u << (8 + n); }
void videoBgDisableSub(int n) { S.mode_sub &= ~(1u << (8 + n)); }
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
static const uint32_t BG_BYTES[2] = { 512 * 1024, 128 * 1024 };
static int bg_init(int e, int layer, BgType type, BgSize size, int map)
{
    int kind = type == BgType_Bmp16 && size == BgSize_B16_256x256 ? 1 : type == BgType_Bmp8 && size == BgSize_B8_256x256 ? 2 : 0;
    uint32_t at = (uint32_t)map * 16 * 1024, io = 0x04000000u + (e ? 0x1000u : 0) + (layer == 3 ? 0x30u : 0x20u);
    if (!kind || layer < 2 || layer > 3 || map < 0 || at >= BG_BYTES[e]) {
        sx_unsupported("a background that isn't a 256 x 256 bitmap");
        return -1;
    }
    S.bg[e][layer].kind = kind;
    S.bg[e][layer].at = at;
    S.bg[e][layer].pri = layer;
    memset((void *)(uintptr_t)io, 0, 16);
    *(vs16 *)(uintptr_t)io = *(vs16 *)(uintptr_t)(io + 6) = 256;       /* as it is: not turned or scaled */
    if (e) videoBgEnableSub(layer); else videoBgEnable(layer);
    return layer + e * 4;
}
int bgInit(int layer, BgType type, BgSize size, int map, int tile) { (void)tile; return bg_init(0, layer, type, size, map); }
int bgInitSub(int layer, BgType type, BgSize size, int map, int tile) { (void)tile; return bg_init(1, layer, type, size, map); }
uint16_t *bgGetGfxPtr(int id) { return (uint16_t *)(void *)(S.vram[id >> 2 & 1] + S.bg[id >> 2 & 1][id & 3].at); }
void bgSetPriority(int id, unsigned p) { S.bg[id >> 2 & 1][id & 3].pri = (int)p; }
void bgShow(int id) { if (id >= 4) videoBgEnableSub(id & 3); else videoBgEnable(id); }
void bgHide(int id) { if (id >= 4) videoBgDisableSub(id & 3); else videoBgDisable(id); }

/* letters are 8 x 8 cells; the 6 x 10 font's first and last rows are nearly always empty, so 8 of its rows fit */
static void say(uint16_t *px, int x, int y, const char *t, int step, int r0, int r1)
{
    int r, b;
    for (; *t && x < SX_W - 6; t++, x += step)
        for (r = r0; r < r1; r++) for (b = 0; b < 6; b++)
            if (*t >= 32 && *t < 127 && (OW_FONT6X10[*t - 32][r] & (0x20 >> b))) px[(y + r - r0) * SX_W + x + b] = 0xFFFF;
}
static PrintConsole the_console;
void consoleClear(void) { memset(S.con, 0, sizeof(S.con)); S.con_x = S.con_y = 0; }
PrintConsole *consoleDemoInit(void) { S.console = 1; consoleClear(); return &the_console; }
static void con_line(void)
{
    S.con_x = 0;
    if (++S.con_y < 24) return;
    memmove(S.con[0], S.con[1], sizeof(S.con[0]) * 23);
    memset(S.con[23], 0, sizeof(S.con[23]));
    S.con_y = 23;
}
int sx_printf(const char *fmt, ...)
{
    char buf[1024], *p;
    va_list va;
    int n, i;
    va_start(va, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, va);
    va_end(va);
    if (!S.console) return n;
    for (p = buf; *p; p++) {
        if (*p == 27 && p[1] == '[') {                    /* ESC [ row ; column H places the next letter, ESC [ 2J clears */
            int a = 0, b = 0;
            for (p += 2; *p && !((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')); p++) {
                if (*p == ';') { a = b; b = 0; }
                else if (*p >= '0' && *p <= '9') b = b * 10 + *p - '0';
            }
            if (*p == 'H') { S.con_y = a > 23 ? 23 : a; S.con_x = b > 31 ? 31 : b; }
            else if (*p == 'J') consoleClear();
            if (!*p) break;
            continue;
        }
        if (*p == '\n') { con_line(); continue; }
        if (S.con_x >= 32) con_line();
        for (i = 0; i < S.con_x; i++) if (!S.con[S.con_y][i]) S.con[S.con_y][i] = ' ';
        S.con[S.con_y][S.con_x++] = *p;
    }
    return n;
}

/* a layer over what is there */
static void draw_layer(uint16_t *out, int e, int layer)
{
    const uint8_t *v = S.vram[e] + S.bg[e][layer].at;
    const uint16_t *pal = sx_bg_palette[e];
    uint32_t io = 0x04000000u + (e ? 0x1000u : 0) + (layer == 3 ? 0x30u : 0x20u), room = BG_BYTES[e] - S.bg[e][layer].at;
    int pa = *(vs16 *)(uintptr_t)io, pb = *(vs16 *)(uintptr_t)(io + 2), pc = *(vs16 *)(uintptr_t)(io + 4), pd = *(vs16 *)(uintptr_t)(io + 6);
    int32_t x0 = (int32_t)((uint32_t)*(vs32 *)(uintptr_t)(io + 8) << 4) >> 4, y0 = (int32_t)((uint32_t)*(vs32 *)(uintptr_t)(io + 12) << 4) >> 4;
    int x, y;
    for (y = 0; y < SX_H; y++) for (x = 0; x < SX_W; x++, out++) {
        int32_t px = (x0 + pb * y + pa * x) >> 8, py = (y0 + pd * y + pc * x) >> 8;
        uint32_t at;
        if ((uint32_t)px > 255 || (uint32_t)py > 255) continue;        /* nothing past the edge */
        at = (uint32_t)py << 8 | (uint32_t)px;
        if (S.bg[e][layer].kind == 1) {
            uint16_t c;
            if (at * 2 + 1 >= room) continue;
            c = ((const uint16_t *)(const void *)v)[at];
            if (c & 0x8000) *out = c;
        } else if (at < room && v[at]) *out = pal[v[at]] | 0x8000;     /* number 0 is see-through */
    }
}
static void dim(uint16_t *px, int level)
{
    int i, k, up = level > 0, n = up ? level : -level;
    for (i = 0; i < SX_W * SX_H; i++) {
        uint32_t c = px[i], out = 0x8000;
        for (k = 0; k < 15; k += 5) { uint32_t v = c >> k & 31; out |= (up ? v + (31 - v) * (uint32_t)n / 16 : v - v * (uint32_t)n / 16) << k; }
        px[i] = (uint16_t)out;
    }
}
static void compose(void)
{
    uint16_t *px[2] = { S.gx_on_bottom ? bottom : top, S.gx_on_bottom ? top : bottom };
    int e, i, pri, layer, d3 = (S.mode & 0x108) == 0x108;
    if (S.mode & 8) sx_gx_draw(S.line3d);
    for (e = 0; e < 2; e++) {
        uint32_t mode = e ? S.mode_sub : S.mode;
        for (i = 0; i < SX_W * SX_H; i++) px[e][i] = sx_bg_palette[e][0] | 0x8000;
        for (pri = 3; pri >= 0; pri--) for (layer = 3; layer >= 0; layer--) {       /* back to front; in a tie the lower layer is in front */
            if (!layer && !e && d3 && (REG_BG0CNT & 3) == pri) {
                for (i = 0; i < SX_W * SX_H; i++) if (S.line3d[i] & 0x8000) px[0][i] = S.line3d[i];
            } else if (layer >= 2 && S.bg[e][layer].kind && S.bg[e][layer].pri == pri && (mode >> (8 + layer) & 1)) draw_layer(px[e], e, layer);
        }
    }
    if (S.console) for (i = 0; i < 24; i++) say(px[1], 1, i * 8, S.con[i], 8, 1, 9);
    for (e = 0; e < 2; e++) if (S.bright[e]) dim(px[e], S.bright[e]);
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
static int audio(int16_t *o, int n)
{
    int k = 0;
    for (; k < n && out_r != out_w; k++) o[k] = out_buf[out_r++ % OUT_N];
    return k;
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
    uint64_t t = sx_now_ns() - S.ran_from;
    uint64_t next = (uint64_t)(sx_stats.frames + 1) * FRAME_CYCLES;
    if (S.clock < next) S.clock = next;
    sx_stats.code_ns = t > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)t;
    sx_stats.frames++;
    compose();
    sound_frame();
    timers_frame();
    if (S.vblank) S.vblank();
    sx_yield();
    S.ran_from = sx_now_ns();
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
    if (!root || n <= (int)strlen(sx_card)) return 0;
    strcpy(root, sx_card);
    return 1;
}
uint32_t ow_nds_usec(void);                   /* new in ow-core 0.3.0 */
uint32_t ow_nds_usec(void) { return (uint32_t)((uint64_t)cpuGetTiming() * 1000u / 33514u); }

void ow_nds_fatal(const char *title, const char *msg)
{
    static char keep[96];
    int i;
    snprintf(keep, sizeof(keep), "%s", msg);
    sx_stats.fatal = keep;
    soundDisable();
    for (;;) {
        for (i = 0; i < SX_W * SX_H; i++) top[i] = bottom[i] = 0x8000;
        say(bottom, 6, 8, title, 6, 0, 10);
        say(bottom, 6, 28, keep, 6, 0, 10);
        sx_yield();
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
int sx_plat_start(uint32_t seed, void *io)
{
    int i;
    if ((uintptr_t)io != 0x04000000u) return 0;
    memset(io, 0, SX_IO_BYTES);
    S.io = (uint8_t *)io;
    S.seed = seed;
    for (i = 0; i < 2; i++) if (!(S.vram[i] = (uint8_t *)calloc(BG_BYTES[i], 1))) return 0;
    S.line3d = (uint16_t *)calloc(SX_W * SX_H, 2);
    if (!S.line3d) return 0;
    sx_stats.prog = SX_PROG_BYTES;
    sx_stats.prog_measured = SX_PROG_MEASURED;
    tables();
    sx_gx_reset();
    return 1;
}
void sx_plat_in(const SxInput *in)
{
    S.in = *in;
    if (S.in.touch_x < 0) S.in.touch_x = 0;
    if (S.in.touch_x > SX_W - 1) S.in.touch_x = SX_W - 1;
    if (S.in.touch_y < 0) S.in.touch_y = 0;
    if (S.in.touch_y > SX_H - 1) S.in.touch_y = SX_H - 1;
    memcpy(S.io, S.regs, sizeof(S.regs));
    S.ran_from = sx_now_ns();
}
void sx_plat_out(void) { memcpy(S.regs, S.io, sizeof(S.regs)); }
void sx_plat_stop(void)
{
    free(S.vram[0]); free(S.vram[1]); free(S.line3d);
    S.vram[0] = S.vram[1] = NULL;
    S.line3d = NULL;
}
void sx_plat_game(SxGame *g)
{
    g->top = top;
    g->bottom = bottom;
    g->audio = audio;
}
