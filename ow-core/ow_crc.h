/* SPDX-License-Identifier: MIT */
#ifndef OW_CRC_H
#define OW_CRC_H
#include <stdint.h>
#include <stddef.h>
/* CRC-32 (IEEE, as zip and PNG); chain calls by passing the previous result, start with 0 */
uint32_t ow_crc32(uint32_t crc, const void *data, size_t n);
/* the same CRC over one 32-bit word as its 4 little-endian bytes, a table lookup per byte at once:
 * ow_crc32_u32(c, v) == ow_crc32(c, bytes of v, 4). For check numbers built from many words (Voxel-X's mix32) */
uint32_t ow_crc32_u32(uint32_t crc, uint32_t v);
#endif
