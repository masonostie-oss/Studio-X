/* Inside the stand-in DSi: what sx_ds.c and sx_gx.c share. SPDX-License-Identifier: MIT */
#ifndef SX_INT_H
#define SX_INT_H
#include "nds.h"
#include "../sx_api.h"
extern SxStats sx_stats;
void sx_unsupported(const char *what);
/* texture banks: bit per bank A..D given to textures, bit per bank E, F, G given to texture palettes */
extern unsigned sx_tex_banks, sx_pal_banks;
void sx_gx_reset(void);
void sx_gx_draw(uint16_t *out);              /* the last flushed 3D picture; bit 15 = something other than the clear plane's alpha 0 */
/* for the texture viewer: texture name id (as glGenTextures gave it). 0 = none, or bigger than side */
int  sx_gx_texture(int id, int side, uint16_t *px, int *w, int *h, int *bytes, int *pal_bytes, const char **fmt);
#endif
