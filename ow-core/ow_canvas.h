/* ow-core canvas: a 15-bit pixel buffer and text in the default 6x10 font (ow_font.h). Moved from Voxel-X's
 * app/app.c (0.9.4); every function draws the same pixels as Voxel-X's own. SPDX-License-Identifier: MIT */
#ifndef OW_CANVAS_H
#define OW_CANVAS_H
#include <stdint.h>

/* a colour from three channels 0..31, with bit 15 set (opaque): blue in bits 10..14, green 5..9, red 0..4.
 * The DS reads it as RGB15 (BGR555 in memory order); the PC converts from the same value */
#define OW_RGB(r, g, b) ((uint16_t)(0x8000 | ((b) << 10) | ((g) << 5) | (r)))
#define OW_TEXT_SHADOW OW_RGB(3, 3, 3)      /* ow_text's drop shadow, one pixel (one scale step) down and right */

/* w by h pixels, row after row; bit 15 = opaque, 0 = see-through */
typedef struct { uint16_t *px; int w, h; } OwCanvas;

/* a solid box, clipped to the canvas (nothing outside it is ever written) */
void ow_fill(OwCanvas *c, int x, int y, int w, int h, uint16_t col);
/* a one-pixel frame around the box x, y, w, h (inside it) */
void ow_outline(OwCanvas *c, int x, int y, int w, int h, uint16_t col);
/* one character at x, y, each font pixel an s by s block; outside 32..126 draws '?' */
void ow_glyph(OwCanvas *c, int x, int y, int ch, uint16_t col, int s);
/* how wide t is at scale s: 6 * s a character */
int  ow_text_w(const char *t, int s);
/* t with a drop shadow (OW_TEXT_SHADOW), from its top left corner. Text that runs off the canvas is still drawn
 * clipped, and counted for the tests (ow_text_clipped) */
void ow_text(OwCanvas *c, int x, int y, const char *t, uint16_t col, int s);
/* the same with another shadow colour; shadow 0 draws none (as Voxel-X's sign letters) */
void ow_text_shadow(OwCanvas *c, int x, int y, const char *t, uint16_t col, uint16_t shadow, int s);
/* t with its shadow, centred across the canvas */
void ow_centred(OwCanvas *c, int y, const char *t, uint16_t col, int s);
/* for the tests: how many ow_text calls ran off their canvas so far, and the last such text (64 bytes kept) */
int  ow_text_clipped(const char **last);
void ow_text_clip_reset(void);
#endif
