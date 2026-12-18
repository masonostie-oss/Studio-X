/* ow-core DS / DSi layer (BlocksDS libnds): start-up, a vblank clock, the SD card, a fatal-error
 * screen and the lid. Drawing and key mapping stay in each game.
 * SPDX-License-Identifier: MIT */
#ifndef OW_NDS_H
#define OW_NDS_H
#include <stdint.h>

/* exception screen, full CPU speed on DSi, vblank counter and CPU timer */
void     ow_nds_boot(void);
uint32_t ow_nds_vblanks(void);        /* 60 per second */
uint32_t ow_nds_ms(void);             /* milliseconds since boot, from the vblank count */
unsigned ow_nds_entropy(void);
/* opens the SD card and writes the folder to use into root: "sd:/" on DSi when it is there,
 * else "fat:/". 1 = ok */
int      ow_nds_storage(char *root, int n);
/* shows title and msg on a text screen and stops */
void     ow_nds_fatal(const char *title, const char *msg);
/* 1 on the frame the lid shuts; pass keysHeld() after scanKeys() */
int      ow_nds_lid_shut(uint32_t held);
/* microseconds from the CPU timing timers (timers 0 and 1, started by ow_nds_boot; 33.514 MHz). Wraps about
 * every two minutes, so use it only to measure a frame's work: subtract two readings as uint32_t */
uint32_t ow_nds_usec(void);

/* hardware fog that fades the far edge into the sky. The depth buffer is far from even, so the table is worked
 * out from the projection: near_fx and far_fx are the projection's near and far planes, from_fx and to_fx where
 * the fade starts and ends, all in GL units as fx32 (Voxel-X: near 154, far FXI(20), a block = FX_ONE / 4,
 * fade from 3/4 of the view distance to all of it). Integer only; within one depth step of Voxel-X's float
 * version. Sets the shift, the start and the 32 densities, and turns GL_FOG on; the game sets glFogColor */
void     ow_nds_fog(int32_t near_fx, int32_t far_fx, int32_t from_fx, int32_t to_fx);
/* the 15-bit depth the hardware compares at distance d_fx, for the same projection */
int      ow_nds_fog_depth(int32_t near_fx, int32_t far_fx, int32_t d_fx);
#endif
