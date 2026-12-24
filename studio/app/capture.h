/* Pictures (.png) and clips (.avi: motion JPEG at 59.83 frames a second, with sound) of the two DSi screens, twice
 * their size. All our own code, no library: players and video editors open both. SPDX-License-Identifier: MIT */
#ifndef SX_CAPTURE_H
#define SX_CAPTURE_H
#include <stdint.h>

enum { CAP_STACKED, CAP_SIDE, CAP_TOP, CAP_LAYOUTS };     /* one over the other, side by side, the top one alone */
extern const char *const CAP_LAYOUT_NAME[CAP_LAYOUTS];

int  cap_picture(const char *path, const uint16_t *top, const uint16_t *bottom, int layout);    /* 1 = written */

/* w x h pixels (RGB555) out of a picture with stride of them a row, twice their size */
int  cap_piece(const char *path, const uint16_t *px, int stride, int w, int h);

typedef struct Clip Clip;
Clip *clip_start(const char *path, int layout, int sound_rate);   /* NULL if the file can't be made */
/* one frame and the sound that goes with it. 0 = the clip is full (about 1.9 GB) or the disk is; end it */
int  clip_frame(Clip *c, const uint16_t *top, const uint16_t *bottom, const int16_t *snd, int n);
int  clip_seconds(const Clip *c);
uint32_t clip_kb(const Clip *c);
int  clip_end(Clip *c);                       /* finishes the file and frees c; 1 = all of it was written */
#endif
