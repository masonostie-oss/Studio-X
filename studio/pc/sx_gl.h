/* The stand-in graphics card's side for sx_pc.c. SPDX-License-Identifier: MIT */
#ifndef SX_GL_SIDE_H
#define SX_GL_SIDE_H
#include <stdint.h>
int  sx_gl_start(int w, int h);               /* a picture this size; 1 = ready */
void sx_gl_stop(void);
void sx_gl_sync(void);
void sx_gl_blind(int on);                     /* 1: draw nothing until it is 0 again; lists are still made */
void sx_gl_take(uint16_t *out);               /* the picture as it is, RGB555 with bit 15 set */
#endif
