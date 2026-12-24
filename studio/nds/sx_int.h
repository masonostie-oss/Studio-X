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
int  ow_nds_storage(char *root, int n);       /* the SD card's folder, with its '/' */
/* no file may be written while shut (counted) */
void sx_shut(int on);
/* recorded steps (sx_play.c), for a game's own file in studio/games. In the hook around the game's tick:
 *   if (sx_mode() == SX_GIVE) { step = sx_next(); play it if there is one, else do nothing } else the tick as it is;
 *   sx_took(step, number) after a tick that ran, where number goes up by one each tick */
int  sx_mode(void);
const uint8_t *sx_next(void);
void sx_took(const uint8_t *step, uint32_t number);
void sx_play_setup(SxGame *g);
#endif
