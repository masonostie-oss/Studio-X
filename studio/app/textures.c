/* The texture viewer: every picture as the PC has it and as it sits in the DSi's texture memory, and what 16 colours
 * would do to it. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the grid */
#define GRID_X 10
#define GRID_Y 46
#define GRID_COLS 22
#define GRID_ROWS 19
#define CELL 20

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
    int i, n = s->game && s->game->info->tex_count && s->game->info->tex_get ? s->game->info->tex_count() : 0;
    StudioTex *t = n ? (StudioTex *)realloc(s->tex, (size_t)n * sizeof(StudioTex)) : NULL;
    s->ntex = 0;
    s->dsi_total = s->dsi16_total = 0;
    if (!t) return;
    s->tex = t;
    for (i = 0; i < n; i++) {
        t = &s->tex[i];
        if (!s->game->info->tex_get(i, &t->t)) break;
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

void textures_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    char b[96], u[16], v[16];
    const StudioTex *t;
    int i, rows, x = GRID_X + GRID_COLS * CELL + 14, w = STUDIO_W - x - 8, y, z;
    if (!s->ntex) studio_load_textures(s);
    if (!s->ntex) { st_text(c, 24, 60, "This game has no textures yet.", INK); return; }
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

    snprintf(b, sizeof(b), "%d. A dot: 16 colours would change it. Scroll down.", s->ntex);
    st_text(c, GRID_X, TOP_Y + 5, b, DIM);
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
    st_text(c, x + 4, y + 7, t->t.name, INK);
    y += 26;
    z = 128 / (t->t.w > t->t.h ? t->t.w : t->t.h);
    st_text(c, x + 4, y, "PC", INK);
    st_text(c, x + 144, y, s->show16 ? "DSi, 16 colours" : "DSi now", INK);
    y += 13;
    picture(c, x + 4, y, t->t.pc, t->t.w, t->t.h, z, t->t.tint);
    if (s->show16 || t->t.has_dsi) picture(c, x + 144, y, s->show16 ? t->c16 : t->t.dsi, t->t.w, t->t.h, z, t->t.tint);
    else st_text(c, x + 150, y + 58, "Not loaded yet", DIM);
    y += 136;
    if (ow_ui_button_lit(&s->ui, c, x + 4, y, 128, 20, "DSi as it is now", !s->show16)) s->show16 = 0;
    if (ow_ui_button_lit(&s->ui, c, x + 144, y, 128, 20, "Try 16 colours", s->show16)) s->show16 = 1;
    y += 30;
    snprintf(b, sizeof(b), "%d by %d, %d colours%s", t->t.w, t->t.h, t->colours, t->t.tint ? ", tinted by the game" : "");
    st_text(c, x + 4, y, b, INK);
    y += 14;
    if (t->t.has_dsi) {
        snprintf(b, sizeof(b), "DSi now: %s, %d bytes", t->t.dsi_format, t->t.dsi_bytes + t->t.dsi_pal_bytes);
        st_text(c, x + 4, y, b, INK);
        y += 14;
    }
    snprintf(b, sizeof(b), "With 16 colours: %d bytes, and %d of %d", t->t.w * t->t.h / 2 + 32, t->changed, t->t.w * t->t.h);
    st_text(c, x + 4, y, b, INK);
    st_text(c, x + 4, y + 11, "pixels change colour", INK);
    y += 32;
    ow_fill(c, x + 4, y - 5, w - 8, 1, LINE);
    st_number(u, sizeof(u), (s->dsi_total + 1023) / 1024);
    st_number(v, sizeof(v), (s->dsi16_total + 1023) / 1024);
    snprintf(b, sizeof(b), "All of these now: %s KB", u);
    st_text(c, x + 4, y, b, INK);
    snprintf(b, sizeof(b), "With 16 colours each: about %s KB (estimate)", v);
    st_text(c, x + 4, y + 13, b, INK);
    y += 34;
    ow_fill(c, x + 4, y - 5, w - 8, 1, LINE);
    st_text(c, x + 4, y, "\"Try 16 colours\" is Studio-X's own quick", DIM);
    st_text(c, x + 4, y + 11, "conversion, to see which pictures suffer.", DIM);
    st_text(c, x + 4, y + 22, "The game's own version may look better.", DIM);
}

