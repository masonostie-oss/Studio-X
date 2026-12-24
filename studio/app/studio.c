/* Studio-X's screens. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INK   OW_RGB(29, 30, 31)
#define DIM   OW_RGB(17, 19, 22)
#define PANEL OW_RGB(4, 5, 7)
#define BACK  OW_RGB(2, 3, 4)
#define LINE  OW_RGB(8, 10, 13)
#define GOOD  OW_RGB(9, 23, 12)
#define AMBER OW_RGB(30, 21, 5)
#define RED   OW_RGB(30, 8, 7)
#define PANEL_X (SCREEN_X + SX_W + 10)
#define PANEL_W (STUDIO_W - PANEL_X - 8)

/* the texture viewer's grid */
#define GRID_X 8
#define GRID_Y 46
#define GRID_COLS 16
#define GRID_ROWS 19
#define CELL 20

static int ran_off;                           /* texts that did not fit, for the checks */
int studio_ran_off(void) { return ran_off; }
static void plain(OwCanvas *c, int x, int y, const char *t, uint16_t col)
{
    if (x < 0 || x + ow_text_w(t, 1) > c->w - 6) ran_off++;
    ow_text_shadow(c, x, y, t, col, 0, 1);
}

static void blit(OwCanvas *c, int x, int y, const uint16_t *px, int w, int h)
{
    int i;
    for (i = 0; i < h; i++) memcpy(c->px + (y + i) * c->w + x, px + i * w, (size_t)w * 2);
}

void studio_init(Studio *s)
{
    memset(s, 0, sizeof(*s));
    ow_ui_init(&s->ui);
    s->sound = 1;
}

void studio_peaks_clear(Studio *s) { memset(s->peak, 0, sizeof(s->peak)); s->lost_peak = 0; }

void studio_open(Studio *s, const SxGame *g)
{
    s->game = g;
    s->paused = s->touching = 0;
    s->nbar = 0;
    s->ntex = 0;
    if (s->sel < 0) s->sel = 0;
    studio_peaks_clear(s);
}

/* ---------------------------------------------------------------- the budget bars */
int studio_percent(const StudioBar *b)
{
    uint64_t p = b->max ? ((uint64_t)b->used * 100 + b->max / 2) / b->max : 0;
    return p > 999 ? 999 : (int)p;
}

static void put_bar(Studio *s, const char *name, const char *unit, uint32_t used, uint32_t max, int kb, int est)
{
    StudioBar *b = &s->bar[s->nbar];
    if (s->nbar >= STUDIO_BARS || !max) return;
    snprintf(b->name, sizeof(b->name), "%s", name);
    snprintf(b->unit, sizeof(b->unit), "%s", unit);
    b->used = used;
    b->max = max;
    b->kb = kb;
    b->estimated = est;
    if (used > s->peak[s->nbar]) s->peak[s->nbar] = used;
    b->peak = s->peak[s->nbar];
    s->nbar++;
}

static void measure(Studio *s)
{
    const SxStats *t = s->game->stats;
    SxMeter m;
    int i;
    s->nbar = 0;
    put_bar(s, "Memory", "KB", t->prog + t->heap, SX_RAM_MAX, 1, !t->prog_measured);
    put_bar(s, "Program", "KB", t->prog, SX_PROG_MAX, 1, !t->prog_measured);
    put_bar(s, "Textures", "KB", t->tex_used, t->tex_max, 1, 0);
    put_bar(s, "Texture palettes", "KB", t->pal_used, t->pal_max, 1, 0);
    put_bar(s, "Vertices", "", (uint32_t)t->verts, SX_VERT_MAX, 0, 0);
    put_bar(s, "Polygons", "", (uint32_t)t->polys, SX_POLY_MAX, 0, 0);
    for (i = 0; s->nbar < STUDIO_BARS && s->game->meter && s->game->meter(i, &m); i++)
        put_bar(s, m.name, m.unit, m.used, m.max, 0, 0);
    if (t->lost > s->lost_peak) s->lost_peak = t->lost;
}

static void number(char *out, size_t n, uint32_t v)      /* 12,345 */
{
    if (v >= 1000000) snprintf(out, n, "%u,%03u,%03u", (unsigned)(v / 1000000), (unsigned)(v / 1000 % 1000), (unsigned)(v % 1000));
    else if (v >= 1000) snprintf(out, n, "%u,%03u", (unsigned)(v / 1000), (unsigned)(v % 1000));
    else snprintf(out, n, "%u", (unsigned)v);
}

static void draw_bar(OwCanvas *c, const StudioBar *b, int x, int y, int w)
{
    char t[64], u[16], m[16];
    int pc = studio_percent(b), in = w - 2, fill, tick;
    uint32_t d = b->kb ? 1024 : 1;
    uint16_t col = pc >= STUDIO_HOT ? RED : pc >= STUDIO_WARN ? AMBER : GOOD;
    snprintf(t, sizeof(t), "%s%s", b->name, b->estimated ? " (estimate)" : "");
    plain(c, x, y, t, INK);
    number(u, sizeof(u), (b->used + d - 1) / d);
    number(m, sizeof(m), b->max / d);
    snprintf(t, sizeof(t), "%s of %s%s%s  %3d%%", u, m, b->unit[0] ? " " : "", b->unit, pc);
    plain(c, x + w - ow_text_w(t, 1), y, t, pc >= STUDIO_WARN ? col : DIM);
    ow_fill(c, x, y + 11, w, 8, LINE);
    ow_fill(c, x + 1, y + 12, in, 6, BACK);
    fill = (int)((uint64_t)(b->used < b->max ? b->used : b->max) * (unsigned)in / b->max);
    ow_fill(c, x + 1, y + 12, fill, 6, col);
    tick = (int)((uint64_t)(b->peak < b->max ? b->peak : b->max) * (unsigned)in / b->max);
    if (b->peak > b->used) ow_fill(c, x + (tick > 1 ? tick : 1), y + 11, 1, 8, INK);
}

/* one line for the tightest thing, or what went wrong */
static uint16_t warning(const Studio *s, char *a, char *b, size_t n)
{
    const SxStats *t = s->game->stats;
    int i, worst = -1, pc = 0;
    b[0] = 0;
    if (t->fatal) { snprintf(a, n, "The game stopped: %.44s", t->fatal); return RED; }
    if (t->heap_refused) {
        snprintf(a, n, "Out of memory: %u KB more was asked for.", (unsigned)((t->heap_refused + 1023) / 1024));
        return RED;
    }
    if (s->lost_peak) {
        snprintf(a, n, "Too much to draw: up to %d polygons were", s->lost_peak);
        snprintf(b, n, "left out of a frame, as on a DSi.");
        return RED;
    }
    for (i = 0; i < s->nbar; i++) if (studio_percent(&s->bar[i]) > pc) { pc = studio_percent(&s->bar[i]); worst = i; }
    if (worst >= 0 && pc >= STUDIO_WARN) {
        snprintf(a, n, "%s: %s its limit, %d%% used.", s->bar[worst].name, pc >= 100 ? "past" : pc >= STUDIO_HOT ? "right at" : "getting near", pc);
        return pc >= STUDIO_HOT ? RED : AMBER;
    }
    if (t->unsupported) { snprintf(a, n, "Not shown: %.46s.", t->unsupported); return AMBER; }
    snprintf(a, n, "Everything fits.");
    return GOOD;
}

/* ---------------------------------------------------------------- the preview */
static void preview(Studio *s, OwCanvas *c)
{
    static const char *const KEYS[][2] = {
        { "Arrows, WASD", "D-pad" }, { "Space  Shift", "A  B" }, { "R  F", "X  Y" }, { "Q  E", "L  R" },
        { "Enter  Tab", "START  SELECT" }, { "Mouse", "Stylus" } };
    char a[96], b[96];
    int i, y = TOP_Y, x = PANEL_X + 8, w = PANEL_W - 16;
    uint16_t col;
    blit(c, SCREEN_X, TOP_Y, s->game->top, SX_W, SX_H);
    blit(c, SCREEN_X, BOTTOM_Y, s->game->bottom, SX_W, SX_H);

    ow_fill(c, PANEL_X, y, PANEL_W, SX_H * 2 + 6, PANEL);
    plain(c, x, y + 7, "DSi budget", INK);
    if (ow_ui_button(&s->ui, c, x + w - 84, y + 3, 84, 18, "Clear peaks")) studio_peaks_clear(s);
    y += 26;
    for (i = 0; i < s->nbar; i++, y += 25) draw_bar(c, &s->bar[i], x, y, w);
    col = warning(s, a, b, sizeof(a));
    ow_fill(c, x, y + 2, 3, 22, col);
    plain(c, x + 9, y + (b[0] ? 3 : 8), a, col);
    if (b[0]) plain(c, x + 9, y + 13, b, col);

    y = TOP_Y + SX_H * 2 + 6 - 154;
    if (ow_ui_button(&s->ui, c, x, y, 84, 20, s->paused ? "Go on" : "Pause")) s->paused = !s->paused;
    if (ow_ui_button(&s->ui, c, x + 90, y, 84, 20, "Restart")) s->want_restart = 1;
    if (ow_ui_button(&s->ui, c, x + 180, y, 96, 20, s->sound ? "Sound is on" : "Sound is off")) s->sound = !s->sound;
    y += 28;
    for (i = 0; i < 6; i++) {
        plain(c, x + (i % 2) * 170, y + i / 2 * 12, KEYS[i][0], DIM);
        plain(c, x + (i % 2) * 170 + 80, y + i / 2 * 12, KEYS[i][1], INK);
    }
    y += 44;
    ow_fill(c, x, y - 4, w, 1, LINE);
    plain(c, x, y, "Counted here, from the game's own DSi code. Edges and", DIM);
    plain(c, x, y + 11, "colours are close to a DSi's, not exact. Memory is", DIM);
    plain(c, x, y + 22, s->game->stats->prog_measured ? "worked out on PC; Program is the real DSi build's size." :
                        "worked out on PC, and Program is a rough estimate.", DIM);
    plain(c, x, y + 33, "Speed is a PC's, so the game's own fps reading means", DIM);
    plain(c, x, y + 44, "nothing here. Only your DSi can tell you that.", DIM);
}

/* ---------------------------------------------------------------- textures */
int studio_to16(const uint16_t *px, int n, uint16_t *out, int *changed)
{
    typedef struct { int r, g, b, n, to; } Col;          /* sums over its n pixels; to = joined to that one */
    static Col k[SX_TEX_SIDE * SX_TEX_SIDE];
    static uint16_t key[SX_TEX_SIDE * SX_TEX_SIDE];
    int i, j, m = 0, clear = 0, left, most;
    *changed = 0;
    if (n > SX_TEX_SIDE * SX_TEX_SIDE) n = SX_TEX_SIDE * SX_TEX_SIDE;
    for (i = 0; i < n; i++) {
        if (!(px[i] & 0x8000)) { clear = 1; continue; }
        for (j = 0; j < m && key[j] != px[i]; j++) ;
        if (j == m) { key[m] = px[i]; memset(&k[m], 0, sizeof(k[m])); k[m].to = m; m++; }
        k[j].r += px[i] & 31; k[j].g += px[i] >> 5 & 31; k[j].b += px[i] >> 10 & 31;
        k[j].n++;
    }
    most = 16 - clear;
    for (left = m; left > most; left--) {
        int bi = 0, bj = 0;
        double best = 1e30;
        for (i = 0; i < m; i++) if (k[i].to == i) for (j = i + 1; j < m; j++) if (k[j].to == j) {
            double r = (double)k[i].r / k[i].n - (double)k[j].r / k[j].n, g = (double)k[i].g / k[i].n - (double)k[j].g / k[j].n,
                   b = (double)k[i].b / k[i].n - (double)k[j].b / k[j].n;
            /* how much joining them moves their pixels; green shows most, blue least */
            double d = (3 * r * r + 6 * g * g + b * b) * k[i].n * k[j].n / (k[i].n + k[j].n);
            if (d < best) { best = d; bi = i; bj = j; }
        }
        k[bi].r += k[bj].r; k[bi].g += k[bj].g; k[bi].b += k[bj].b; k[bi].n += k[bj].n;
        k[bj].to = bi;
    }
    for (i = 0; i < n; i++) {
        out[i] = 0;
        if (!(px[i] & 0x8000)) continue;
        for (j = 0; key[j] != px[i]; j++) ;
        while (k[j].to != j) j = k[j].to;
        out[i] = OW_RGB((k[j].r + k[j].n / 2) / k[j].n, (k[j].g + k[j].n / 2) / k[j].n, (k[j].b + k[j].n / 2) / k[j].n);
        *changed += out[i] != px[i];
    }
    return m + clear;
}

void studio_load_textures(Studio *s)
{
    int i, n = s->game && s->game->tex_count ? s->game->tex_count() : 0;
    StudioTex *t = n ? (StudioTex *)realloc(s->tex, (size_t)n * sizeof(StudioTex)) : NULL;
    s->ntex = 0;
    s->dsi_total = s->dsi16_total = 0;
    if (!t) return;
    s->tex = t;
    for (i = 0; i < n; i++) {
        t = &s->tex[i];
        if (!s->game->tex_get(i, &t->t)) break;
        t->colours = studio_to16(t->t.pc, t->t.w * t->t.h, t->c16, &t->changed);
        s->dsi_total += (uint32_t)(t->t.dsi_bytes + t->t.dsi_pal_bytes);
        s->dsi16_total += (uint32_t)(t->t.w * t->t.h / 2 + 32);
    }
    s->ntex = i;
    if (s->sel >= s->ntex) s->sel = 0;
}

/* one picture, each texel z by z, over a check pattern where it is see-through */
static void picture(OwCanvas *c, int x, int y, const uint16_t *px, int w, int h, int z, uint16_t tint)
{
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) {
        uint16_t v = px[j * w + i];
        if (!(v & 0x8000)) v = ((i / 2 + j / 2) & 1) ? OW_RGB(8, 8, 9) : OW_RGB(6, 6, 7);
        else if (tint) v = OW_RGB((v & 31) * (tint & 31) / 31, (v >> 5 & 31) * (tint >> 5 & 31) / 31, (v >> 10 & 31) * (tint >> 10 & 31) / 31);
        ow_fill(c, x + i * z, y + j * z, z, z, v);
    }
}

static void textures(Studio *s, const StudioInput *in, OwCanvas *c)
{
    char b[96], u[16], v[16];
    const StudioTex *t;
    int i, rows, x = GRID_X + GRID_COLS * CELL + 14, w = STUDIO_W - x - 8, y, z;
    if (!s->ntex) studio_load_textures(s);
    if (!s->ntex) { plain(c, 8, 60, "This game has no pictures to show here yet.", INK); return; }
    rows = (s->ntex + GRID_COLS - 1) / GRID_COLS;
    if (in->dx || in->dy) {
        i = s->sel + in->dx + in->dy * GRID_COLS;
        if (i >= 0 && i < s->ntex) s->sel = i;
        if (s->sel / GRID_COLS < s->scroll) s->scroll = s->sel / GRID_COLS;
        if (s->sel / GRID_COLS >= s->scroll + GRID_ROWS) s->scroll = s->sel / GRID_COLS - GRID_ROWS + 1;
    }
    s->scroll -= in->wheel * 2;
    if (s->scroll > rows - GRID_ROWS) s->scroll = rows - GRID_ROWS;
    if (s->scroll < 0) s->scroll = 0;

    snprintf(b, sizeof(b), "%d pictures. A dot means 16 colours would change it.", s->ntex);
    plain(c, GRID_X, TOP_Y + 5, b, DIM);
    ow_fill(c, GRID_X - 2, GRID_Y - 2, GRID_COLS * CELL + 4, GRID_ROWS * CELL + 4, PANEL);
    for (i = s->scroll * GRID_COLS; i < s->ntex && i < (s->scroll + GRID_ROWS) * GRID_COLS; i++) {
        int gx = GRID_X + i % GRID_COLS * CELL, gy = GRID_Y + (i / GRID_COLS - s->scroll) * CELL;
        t = &s->tex[i];
        if (s->ui.released && ow_ui_tapped(&s->ui, gx, gy, CELL, CELL)) s->sel = i;
        if (t->t.w <= 16 && t->t.h <= 16)
            picture(c, gx + 2, gy + 2, s->show16 ? t->c16 : t->t.has_dsi ? t->t.dsi : t->t.pc, t->t.w, t->t.h, 1, t->t.tint);
        if (t->changed) ow_fill(c, gx + CELL - 4, gy + 1, 3, 3, AMBER);
        if (i == s->sel) ow_outline(c, gx, gy, CELL, CELL, INK);
    }

    t = &s->tex[s->sel];
    y = TOP_Y;
    ow_fill(c, x - 4, y, w + 8, SX_H * 2 + 6, PANEL);
    plain(c, x + 4, y + 7, t->t.name, INK);
    y += 26;
    z = 128 / (t->t.w > t->t.h ? t->t.w : t->t.h);
    plain(c, x + 4, y, "PC", INK);
    plain(c, x + 144, y, s->show16 ? "DSi, 16 colours" : "DSi now", INK);
    y += 13;
    picture(c, x + 4, y, t->t.pc, t->t.w, t->t.h, z, t->t.tint);
    if (s->show16 || t->t.has_dsi) picture(c, x + 144, y, s->show16 ? t->c16 : t->t.dsi, t->t.w, t->t.h, z, t->t.tint);
    else plain(c, x + 150, y + 58, "Not loaded yet", DIM);
    y += 136;
    if (ow_ui_button_lit(&s->ui, c, x + 4, y, 128, 20, "DSi as it is now", !s->show16)) s->show16 = 0;
    if (ow_ui_button_lit(&s->ui, c, x + 144, y, 128, 20, "Try 16 colours", s->show16)) s->show16 = 1;
    y += 30;
    snprintf(b, sizeof(b), "%d by %d, %d colours%s", t->t.w, t->t.h, t->colours, t->t.tint ? ", tinted by the game" : "");
    plain(c, x + 4, y, b, INK);
    y += 14;
    if (t->t.has_dsi) {
        snprintf(b, sizeof(b), "DSi now: %s, %d bytes", t->t.dsi_format, t->t.dsi_bytes + t->t.dsi_pal_bytes);
        plain(c, x + 4, y, b, INK);
        y += 14;
    }
    snprintf(b, sizeof(b), "With 16 colours: %d bytes, and %d of %d", t->t.w * t->t.h / 2 + 32, t->changed, t->t.w * t->t.h);
    plain(c, x + 4, y, b, INK);
    plain(c, x + 4, y + 11, "pixels change colour", INK);
    y += 32;
    ow_fill(c, x + 4, y - 5, w - 8, 1, LINE);
    number(u, sizeof(u), (s->dsi_total + 1023) / 1024);
    number(v, sizeof(v), (s->dsi16_total + 1023) / 1024);
    snprintf(b, sizeof(b), "All of these now: %s KB", u);
    plain(c, x + 4, y, b, INK);
    snprintf(b, sizeof(b), "With 16 colours each: about %s KB (estimate)", v);
    plain(c, x + 4, y + 13, b, INK);
    y += 34;
    ow_fill(c, x + 4, y - 5, w - 8, 1, LINE);
    plain(c, x + 4, y, "\"Try 16 colours\" is Studio-X's own quick", DIM);
    plain(c, x + 4, y + 11, "conversion, to see which pictures suffer.", DIM);
    plain(c, x + 4, y + 22, "The game's own version may look better.", DIM);
}

/* ---------------------------------------------------------------- a frame */
void studio_frame(Studio *s, const StudioInput *in, OwCanvas *c)
{
    OwUiInput u;
    char b[64];
    int over = in->ptr_x >= SCREEN_X && in->ptr_x < SCREEN_X + SX_W && in->ptr_y >= BOTTOM_Y && in->ptr_y < BOTTOM_Y + SX_H, x;

    if (in->restart) s->want_restart = 1;
    if (in->pause) s->paused = !s->paused;
    if (in->tab) s->tab = !s->tab;
    if (!in->ptr_down) s->touching = 0;
    else if (!s->ui.was_down && over && !s->tab) s->touching = 1;     /* a press that began on the bottom screen */

    if (s->game) {
        if (!s->tab && !s->paused) {
            SxInput g;
            g.keys = in->keys & ~(uint32_t)SX_TOUCH;
            if (s->touching) g.keys |= SX_TOUCH;
            g.touch_x = in->ptr_x - SCREEN_X;
            g.touch_y = in->ptr_y - BOTTOM_Y;
            s->game->step(&g);
        }
        measure(s);
    }

    memset(&u, 0, sizeof(u));
    u.ptr_down = in->ptr_down && !s->touching;
    u.ptr_x = in->ptr_x;
    u.ptr_y = in->ptr_y;
    u.ptr_moved = in->ptr_moved;
    ow_ui_begin(&s->ui, &u);
    ow_fill(c, 0, 0, c->w, c->h, BACK);
    ow_fill(c, 0, 0, c->w, 20, PANEL);
    plain(c, 8, 5, "STUDIO-X", INK);
    if (s->game) {
        if (ow_ui_button_lit(&s->ui, c, 76, 1, 70, 18, "Preview", !s->tab)) s->tab = 0;
        if (ow_ui_button_lit(&s->ui, c, 150, 1, 70, 18, "Textures", s->tab)) s->tab = 1;
        snprintf(b, sizeof(b), "%.24s %.12s%s", s->game->name, s->game->version, s->paused ? "  PAUSED" : "");
        x = c->w - 8 - ow_text_w(b, 1);
        plain(c, x, 5, b, INK);
        if (s->ngames > 1 && ow_ui_button(&s->ui, c, x - 82, 1, 74, 18, "Next game")) s->want_game = (s->which + 1) % s->ngames + 1;
        if (s->tab) textures(s, in, c);
        else preview(s, c);
    } else {
        plain(c, 24, 60, s->problem ? s->problem : "No game is open.", INK);
        plain(c, 24, 76, "Games go in the \"games\" folder beside Studio-X.exe.", DIM);
    }
    ow_ui_end(&s->ui);
}
