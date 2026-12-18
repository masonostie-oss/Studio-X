/* ow-core fixed-point helpers beyond ow_fx.h: absolute value, min, max, clamp and a 64-bit integer square root.
 * The same names and results as Unit-X's if_math.h, which grew them first. ow_fx.h does not include this file,
 * so a game that still keeps its own copies is not disturbed; on its next ow-core refresh it can drop them and
 * include this instead. Integer only. SPDX-License-Identifier: MIT */
#ifndef OW_FXMATH_H
#define OW_FXMATH_H
#include "ow_fx.h"

static inline fx32 fx_abs(fx32 a) { return a < 0 ? -a : a; }
static inline fx32 fx_min(fx32 a, fx32 b) { return a < b ? a : b; }
static inline fx32 fx_max(fx32 a, fx32 b) { return a > b ? a : b; }
static inline fx32 fx_clamp(fx32 v, fx32 lo, fx32 hi) { return v < lo ? lo : (v > hi ? hi : v); }
/* floor(sqrt(v)), bit by bit with no divide (the DSi has no fast divider). For an fx32 length:
 * (fx32)fx_isqrt64((uint64_t)((int64_t)x * x + (int64_t)z * z)) */
uint32_t fx_isqrt64(uint64_t v);
#endif
