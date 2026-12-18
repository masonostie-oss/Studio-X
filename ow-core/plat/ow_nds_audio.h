/* ow-core DSi sound output: one hardware channel loops a ring of mono 16-bit samples forever, and ARM9
 * timers 2 and 3 count the samples it has played (ow_nds_boot owns timers 0 and 1, the CPU timing pair).
 * Each frame the game's fill function writes up to OW_NDS_AUDIO_LEAD samples ahead of the play position and
 * the rest is cleared, so a long frame plays silence, not a loop of old sound. Uses the libnds sound FIFO,
 * which the stock ARM7 (arm7_minimal) serves. Moved here from Voxel-X 0.9.1. SPDX-License-Identifier: MIT */
#ifndef OW_NDS_AUDIO_H
#define OW_NDS_AUDIO_H
#include <stdint.h>

typedef void (*OwAudioFill)(void *user, int16_t *out, int frames);

#define OW_NDS_AUDIO_RATE 16384             /* the sound clock's reload is 1024, so timers stay in step */
#define OW_NDS_AUDIO_RING 8192              /* 0.5 s; a power of two that divides the 65536 count */
#define OW_NDS_AUDIO_LEAD 1536              /* about 94 ms written ahead, enough for a slow frame */

/* soundEnable, the ring, the timers and the looping channel. Call after ow_nds_boot */
void ow_nds_audio_start(OwAudioFill fill, void *user);
/* once a frame */
void ow_nds_audio_pump(void);
#endif
