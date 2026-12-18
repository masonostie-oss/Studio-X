/* SPDX-License-Identifier: MIT */
#include "ow_rng.h"

uint32_t ow_hash32(uint64_t seed, uint32_t a, uint32_t b)
{
    uint32_t h = (uint32_t)seed * 0x9E3779B1u ^ (uint32_t)(seed >> 32) * 0x85EBCA77u ^ a * 0xC2B2AE3Du ^ b * 0x27D4EB2Fu;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}
