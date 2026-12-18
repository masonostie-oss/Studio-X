/* SPDX-License-Identifier: MIT */
#include "ow_crc.h"

uint32_t ow_crc32(uint32_t crc, const void *data, size_t n)
{
    static uint32_t t[256];
    const uint8_t *p = (const uint8_t *)data;
    if (!t[1]) {
        uint32_t i, k, c;
        for (i = 0; i < 256; i++) {
            for (c = i, k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
    }
    crc = ~crc;
    while (n--) crc = t[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

uint32_t ow_crc32_u32(uint32_t crc, uint32_t v)
{
    static uint32_t t[4][256];
    if (!t[0][1]) {
        uint32_t i, k, c;
        for (i = 0; i < 256; i++) {
            for (c = i, k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[0][i] = c;
        }
        for (i = 0; i < 256; i++) for (k = 1; k < 4; k++) t[k][i] = t[0][t[k - 1][i] & 0xFF] ^ (t[k - 1][i] >> 8);
    }
    v ^= ~crc;
    return ~(t[3][v & 0xFF] ^ t[2][(v >> 8) & 0xFF] ^ t[1][(v >> 16) & 0xFF] ^ t[0][v >> 24]);
}
