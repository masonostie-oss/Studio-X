/* ow-core random numbers.
 * Two kinds, kept apart on purpose:
 *  - ow_rng_next: the simulation's own sequence. Its state is part of the saved and hashed state, so a replay
 *    draws the same numbers in the same order. Only simulation code calls it.
 *  - ow_hash32: decoration (rain streaks, sparkles, a sound's pitch wobble). It draws nothing from the
 *    simulation's sequence, so adding a raindrop never changes where a creature walks. Give it the world seed
 *    and a place or a time, and the same inputs always give the same number.
 * Both match Voxel-X (rand_next in core/sim.c, whash in core/weather.c) bit for bit. SPDX-License-Identifier: MIT */
#ifndef OW_RNG_H
#define OW_RNG_H
#include <stdint.h>

/* the C library's classic step; 15 useful bits out (0..32767) */
static inline uint32_t ow_rng_next(uint32_t *state)
{
    *state = *state * 1103515245u + 12345u;
    return *state >> 16;
}
/* 0..n-1 for n from 1 to 32768 (no divide) */
static inline uint32_t ow_rng_below(uint32_t *state, uint32_t n) { return ((ow_rng_next(state) & 0x7FFFu) * n) >> 15; }

/* a well-mixed 32-bit number from a 64-bit seed and two inputs */
uint32_t ow_hash32(uint64_t seed, uint32_t a, uint32_t b);
#endif
