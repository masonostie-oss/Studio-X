/* ow-core game controller, as numbers: the same in every build. The platform fills an OwPad (on Windows
 * plat/ow_win_pad.c reads an XInput controller); this file turns it into button bits a game maps to its own
 * actions, so a step's input is made the same way from keys or a pad and replays still match.
 * From Voxel-X 0.9.2. Integer only. SPDX-License-Identifier: MIT */
#ifndef OW_PAD_H
#define OW_PAD_H
#include <stdint.h>

typedef struct {
    int on;                           /* a controller is connected */
    uint32_t buttons;                 /* OW_PAD_ bits as XInput lays them out */
    int lt, rt;                       /* triggers 0..255 */
    int lx, ly, rx, ry;               /* sticks -32768..32767, + = right and up */
} OwPad;

enum {
    OW_PAD_UP = 0x0001, OW_PAD_DOWN = 0x0002, OW_PAD_LEFT = 0x0004, OW_PAD_RIGHT = 0x0008,
    OW_PAD_START = 0x0010, OW_PAD_BACK = 0x0020, OW_PAD_LS = 0x0040, OW_PAD_RS = 0x0080,
    OW_PAD_LB = 0x0100, OW_PAD_RB = 0x0200,
    OW_PAD_A = 0x1000, OW_PAD_B = 0x2000, OW_PAD_X = 0x4000, OW_PAD_Y = 0x8000
};
/* added by ow_pad_bits, in places XInput leaves free: the triggers, and the left stick's four directions */
#define OW_PAD_LT 0x00400u
#define OW_PAD_RT 0x00800u
#define OW_PAD_SU 0x10000u
#define OW_PAD_SD 0x20000u
#define OW_PAD_SL 0x40000u
#define OW_PAD_SR 0x80000u

/* the buttons plus the trigger and left-stick bits. prev is last frame's result: a trigger turns on past 40 and
 * off under 20, a stick direction on past 13000 and off under 9000, so a held press near the edge doesn't flicker */
uint32_t ow_pad_bits(const OwPad *p, uint32_t prev);

/* a game's table from pad bits to its own action bits; an entry fires if any of its pad bits is down */
typedef struct { uint32_t pad, act; } OwPadMap;
/* ORs the actions held (bits) and newly pressed (bits & ~prev) into *held and *pressed */
void ow_pad_map(const OwPadMap *map, int n, uint32_t bits, uint32_t prev, uint32_t *held, uint32_t *pressed);

/* a stick to -1024..1024: nothing inside the dead zone (Voxel-X: 7000, about 21%), then a curve halfway between
 * straight and squared, so a small push aims finely and a full push turns fast */
int ow_stick_curve(int v, int dead);

/* stick look without drift: adds amount (in 1/1024 steps) to *carry and returns the whole steps, keeping the
 * remainder for next frame. A slow push still turns, and nothing is lost to rounding */
int ow_look_carry(int32_t *carry, int32_t amount);

#endif
