/* ow-core: the shared engine core of the Ostie Works X line. Pure C99, integer only,
 * no OS or GPU headers beyond stdio. SPDX-License-Identifier: MIT */
#ifndef OW_H
#define OW_H
#define OW_CORE_VERSION "0.3.0"
#include "ow_fx.h"
#include "ow_bytes.h"
#include "ow_crc.h"
#include "ow_arena.h"
#include "ow_log.h"
#include "ow_replay.h"
/* 0.3.0: from Voxel-X. ow_fxmath.h is left out on purpose (see its top), and so is ow_font.h (a table) */
#include "ow_rng.h"
#include "ow_tick.h"
#include "ow_pad.h"
#include "ow_kv.h"
#include "ow_canvas.h"
#include "ow_ui.h"
#include "ow_synth.h"
#include "ow_mix.h"
#include "ow_song.h"
#endif
