/* ow-core Windows sound output (winmm waveOut): mono 16-bit in a ring of small buffers, topped up from the
 * main loop, so there is no thread and a frame never waits on the device. Link with -lwinmm.
 * The game's fill function writes the samples (for example ow_mix_fill with an OwMix).
 * Moved here from Voxel-X 0.9.1. SPDX-License-Identifier: MIT */
#ifndef OW_WIN_AUDIO_H
#define OW_WIN_AUDIO_H
#include <stdint.h>

typedef void (*OwAudioFill)(void *user, int16_t *out, int frames);

#define OW_WIN_AUDIO_BUFS 6                 /* 6 x 512 samples: about 140 ms queued at 22050 Hz */
#define OW_WIN_AUDIO_LEN  512

/* opens the default device at rate (Voxel-X: 22050). 0 = no device: the game plays on, silent */
int  ow_win_audio_open(int rate, OwAudioFill fill, void *user);
/* once a frame: refills, in order, every buffer the device has finished */
void ow_win_audio_pump(void);
void ow_win_audio_close(void);
#endif
