/* ow-core canvas and text. SPDX-License-Identifier: MIT */
#include "ow_canvas.h"
#include "ow_font.h"
#include <stdio.h>
#include <string.h>

void ow_fill(OwCanvas *c, int x, int y, int w, int h, uint16_t col)
{
    int i, j;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > c->w) w = c->w - x;
    if (y + h > c->h) h = c->h - y;
    for (j = 0; j < h; j++) {
        uint16_t *p = c->px + (y + j) * c->w + x;
        for (i = 0; i < w; i++) p[i] = col;
    }
}

void ow_outline(OwCanvas *c, int x, int y, int w, int h, uint16_t col)
{
    ow_fill(c, x, y, w, 1, col); ow_fill(c, x, y + h - 1, w, 1, col);
    ow_fill(c, x, y, 1, h, col); ow_fill(c, x + w - 1, y, 1, h, col);
}

void ow_glyph(OwCanvas *c, int x, int y, int ch, uint16_t col, int s)
{
    int r, b;
    if (ch < 32 || ch > 126) ch = '?';
    for (r = 0; r < OW_GLYPH_H; r++) for (b = 0; b < OW_GLYPH_W; b++)
        if (OW_FONT6X10[ch - 32][r] & (0x20 >> b)) ow_fill(c, x + b * s, y + r * s, s, s, col);
}

int ow_text_w(const char *t, int s) { return (int)strlen(t) * OW_GLYPH_W * s; }

static int clip_n;
static char clip_last[64];

void ow_text_shadow(OwCanvas *c, int x, int y, const char *t, uint16_t col, uint16_t shadow, int s)
{
    if (x < 0 || y < 0 || x + ow_text_w(t, s) > c->w || y + OW_GLYPH_H * s > c->h) {
        clip_n++;
        snprintf(clip_last, sizeof(clip_last), "%s", t);
    }
    for (; *t; t++, x += OW_GLYPH_W * s) {
        if (shadow) ow_glyph(c, x + s, y + s, (unsigned char)*t, shadow, s);
        ow_glyph(c, x, y, (unsigned char)*t, col, s);
    }
}

void ow_text(OwCanvas *c, int x, int y, const char *t, uint16_t col, int s)
{
    ow_text_shadow(c, x, y, t, col, OW_TEXT_SHADOW, s);
}

void ow_centred(OwCanvas *c, int y, const char *t, uint16_t col, int s)
{
    ow_text(c, (c->w - ow_text_w(t, s)) / 2, y, t, col, s);
}

int ow_text_clipped(const char **last)
{
    if (last) *last = clip_last;                    /* "" while nothing ran off */
    return clip_n;
}

void ow_text_clip_reset(void)
{
    clip_n = 0;
    clip_last[0] = 0;
}
