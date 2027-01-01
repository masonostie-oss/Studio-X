# ow-core 0.3.1

The core of Studio X, the engine of the Ostie Works X line. `ow-core` is its folder and code name. Used by Voxel-X and Unit-X, and next by Civil-Cities-X.
Pure C99, integer only, no OS or GPU headers beyond `stdio.h`, so every machine computes the same numbers.

| File | What it holds |
| --- | --- |
| `ow_fx.h`, `ow_fx.c`, `ow_sintab.h` | `fx32` 20.12 fixed point, `floor_shift`, `fx_mul`, `fx_div`, `fx_sin`, `fx_cos` (65,536 angle steps, table of 1,024) |
| `ow_bytes.h` | little-endian 16, 32 and 64-bit read and write |
| `ow_crc.h`, `ow_crc.c` | CRC-32 (IEEE) |
| `ow_arena.h`, `ow_arena.c` | an arena that hands out pieces of one block of memory |
| `ow_log.h`, `ow_log.c` | record logs: checked records for crash-safe saves, `ow_put` with a power-cut test hook, flush and sync |
| `ow_replay.h`, `ow_replay.c` | replay files: a game's header, fixed-size input frames in chunks, a checked trailer |
| `ow_fxmath.h`, `ow_fxmath.c` | 0.3.0: `fx_abs`, `fx_min`, `fx_max`, `fx_clamp`, `fx_isqrt64` (as Unit-X's `if_math.h`; not in `ow.h`, see below) |
| `ow_rng.h`, `ow_rng.c` | 0.3.0: the simulation's random sequence (`ow_rng_next`) and a seed hash for decoration (`ow_hash32`) |
| `ow_crc.h` | 0.3.0 adds `ow_crc32_u32`, the same CRC one 32-bit word at a time, for check numbers |
| `ow_tick.h` | 0.3.0: the fixed-step clock (`OwTick`, capped, holds one step on a stall) and work-unit budgets (`OwBudget`) |
| `ow_frame.h` | the frame clock: whole milliseconds for each frame that add up to the real time, and the hold on the frame rate |
| `ow_limits.h` | 0.3.1: one list of limits with a number for each machine (DSi, in between, PC): constants in a one-machine build, picked as it runs on a PC. Include it from your own list; it is not in `ow.h` |
| `ow_pad.h`, `ow_pad.c` | 0.3.0: a controller as numbers: button bits with trigger and stick hysteresis, action maps, stick curve, look carry |
| `ow_kv.h`, `ow_kv.c` | 0.3.0: `key=value` settings files: range-checked getters, unknown keys kept, power-cut-safe save |
| `ow_font.h`, `ow_canvas.h`, `ow_canvas.c` | 0.3.0: a 6x10 font and drawing on a 15-bit pixel buffer (fills, outlines, text, shadow, clipping) |
| `ow_ui.h`, `ow_ui.c` | 0.3.0: the menu kit: buttons, rows, switches, sliders, segments, key grid, focus for pad and d-pad, touch taps and swipes, toasts, messages, per-platform settings lists, a rumble timer |
| `ow_synth.h`, `ow_synth.c` | 0.3.0: sound made in code: noise, waves, filters, knocks, hisses, bubbles, voices, plucks, clangs |
| `ow_mix.h`, `ow_mix.c` | 0.3.0: the mixer: voices with pitch and volume, distance fade, ambience, music with fades, a limiter |
| `ow_song.h`, `ow_song.c` | 0.3.0: songs written in code, played from a game's table (only our own music, never anyone else's) |
| `ow.h` | includes all of the above except `ow_fxmath.h`, `ow_font.h`, `ow_frame.h` and `ow_limits.h` |
| `plat/ow_win.h`, `plat/ow_win.c` | Windows layer: one Win32 window with an OpenGL 1.1 context, key and mouse state (0.3.0: Alt, F10 and the middle button too, so they can be bound), mouse-look, F11 full screen, dropped files, frame timing |
| `plat/ow_win_pad.h`, `plat/ow_win_pad.c` | 0.3.0: an XInput controller, its DLL loaded at run time, and rumble |
| `plat/ow_win_audio.h`, `plat/ow_win_audio.c` | 0.3.0: sound out through `waveOut` (link `-lwinmm`), topped up each frame, no thread |
| `plat/ow_nds.h`, `plat/ow_nds.c` | DS / DSi layer (BlocksDS): start-up, vblank clock, SD card folder, error screen, lid; 0.3.0 adds a microsecond clock and integer hardware fog |
| `plat/ow_nds_audio.h`, `plat/ow_nds_audio.c` | 0.3.0: DSi sound: a looping ring counted by timers 2 and 3, written ahead each frame |
| `kit/ow_powercut.h` | 0.3.0: the power-cut test for a game's host tests: cut at every byte, the old state or the new, never a mix |
| `kit/float-guard.sh`, `kit/sync-ow-core.sh` | 0.3.0: the float guard and the pinned-copy refresh, for each game's repo |

`make` here builds `build/libow.a` and runs three test programs, which need nothing from any game:
`tests/test_ow.c` (core, settings power cuts), `tests/test_ui.c` (57 menu frames, `ui check: 6FD992D3`) and
`tests/test_audio.c` (effects, mixer and three demo songs, `audio check: 37D9D1FE`). `make songs` writes the
demo songs to `build/sounds/` as `.wav` files to listen to.

Everything new in 0.3.0 was moved from Voxel-X (and `ow_fxmath` from Unit-X) and gives the same output as the
game's own code: the menu kit draws the same pixels as Voxel-X's menus, the sound kit the same samples as
Voxel-X 0.9.1's sound, and the hashes and random numbers the same values. Voxel-X and Unit-X were built and
tested against this ow-core in a scratch copy, and their check numbers did not move.

`ow_fxmath.h` is not in `ow.h` because Unit-X still defines the same helpers in its own `if_math.h`. When a game
refreshes its copy, it can drop its own and include `ow_fxmath.h` instead.

Rules: no floating point (`make float-guard`), and never change the bytes a function writes or the number
it returns, because saves, replays and check numbers in the games depend on them. A change that must alter
them gets a new function or a new file version instead.

The `plat/` layers are not part of `libow.a` or the host tests, because they need Windows or the DS:
each game compiles `plat/ow_win.c` into its Windows build and `plat/ow_nds.c` into its DS build
(include them as `"plat/ow_win.h"` and `"plat/ow_nds.h"` with `-Iow-core`). They hold only what every game
needs; drawing and key mapping stay in each game. A game that wants sound adds `plat/ow_win_audio.c` (and
`-lwinmm`) or `plat/ow_nds_audio.c`, and for a controller `plat/ow_win_pad.c`. Voxel-X's region-and-commit save scheme stays in its
`core/save.c`, built on `ow_log`, until a second game needs it.

A game's own CI can call `.github/workflows/ow-game.yml` in this repo (a reusable workflow) to run its tests,
require its check numbers, and build the Windows `.exe` and the DSi `.nds` the same way as every other game.

## Where it lives
The source of truth is this folder in the Studio-X repo (moved here from Voxel-X on Dec 16, 2026, unchanged).
Each game keeps a pinned copy in its own `ow-core/` folder, refreshed with that game's
`tools/sync-ow-core.sh /path/to/Studio-X`, and then runs its own `make test` to prove its check numbers did
not move. Change ow-core here, never in a game's copy. The shared rules every game follows are in
`docs/shared-rules.md`.
