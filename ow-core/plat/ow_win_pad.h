/* ow-core Windows controller: an XInput pad, with the DLL loaded at run time (xinput1_4, then 1_3, then
 * 9_1_0), so the game starts on any Windows and needs no import library. Fills the shared OwPad (ow_pad.h).
 * From Voxel-X 0.9.2. SPDX-License-Identifier: MIT */
#ifndef OW_WIN_PAD_H
#define OW_WIN_PAD_H
#include "ow_pad.h"

/* finds XInput; 0 = none on this Windows (the game just has no pad) */
int  ow_win_pad_open(void);
/* this frame's pad. With none connected it looks for one once a second (ms = time since last call),
 * because asking an empty slot is slow */
void ow_win_pad_read(OwPad *p, int ms);
/* 0..100 on both motors; sent only when it changes, 0 stops */
void ow_win_pad_rumble(int level);
#endif
