/* SPDX-License-Identifier: MIT */
#include "ow_pad.h"

uint32_t ow_pad_bits(const OwPad *p, uint32_t prev)
{
    uint32_t b = p->buttons;
    const int on = 13000, off = 9000;
    if (!p->on) return 0;
    if (p->lt > ((prev & OW_PAD_LT) ? 20 : 40)) b |= OW_PAD_LT;
    if (p->rt > ((prev & OW_PAD_RT) ? 20 : 40)) b |= OW_PAD_RT;
    if (p->ly > ((prev & OW_PAD_SU) ? off : on)) b |= OW_PAD_SU;
    if (p->ly < -((prev & OW_PAD_SD) ? off : on)) b |= OW_PAD_SD;
    if (p->lx < -((prev & OW_PAD_SL) ? off : on)) b |= OW_PAD_SL;
    if (p->lx > ((prev & OW_PAD_SR) ? off : on)) b |= OW_PAD_SR;
    return b;
}

void ow_pad_map(const OwPadMap *map, int n, uint32_t bits, uint32_t prev, uint32_t *held, uint32_t *pressed)
{
    uint32_t pr = bits & ~prev;
    int i;
    for (i = 0; i < n; i++) {
        if (bits & map[i].pad) *held |= map[i].act;
        if (pr & map[i].pad) *pressed |= map[i].act;
    }
}

int ow_stick_curve(int v, int dead)
{
    int a = v < 0 ? -v : v, s;
    if (dead < 0) dead = 0;
    if (dead > 32000) dead = 32000;
    if (a <= dead) return 0;
    if (a > 32767) a = 32767;
    s = (a - dead) * 1024 / (32767 - dead);
    s = (s * s + s * 1024) / 2048;
    return v < 0 ? -s : s;
}

int ow_look_carry(int32_t *carry, int32_t amount)
{
    int32_t d;
    *carry += amount;
    d = *carry / 1024;                                 /* toward zero, as Voxel-X: the remainder keeps its sign */
    *carry -= d * 1024;
    return (int)d;
}
