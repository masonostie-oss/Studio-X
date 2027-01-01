# Studio X shared rules

Studio X is the engine and the workshop together; ow-core is the folder name of the engine's core. A game can say
"Made with Studio X".

One page of rules every X-line game follows (Voxel-X, Unit-X, Civil-Cities-X, and later Civil-Auto-X and Spar-X).
They settle the places where the design pack in `docs/ow-categories/` disagreed with itself or with the code.
Where this page and the design pack differ, this page wins. Written Dec 16, 2026; lessons from Voxel X added
Dec 18, 2026 with ow-core 0.3.0. Checked against the games' code on Dec 31, 2026.

## 1. Numbers
- **Fixed point:** `fx32` is 20.12 (`FX_ONE` = 4096), from `ow-core/ow_fx.h`. Games never define their own.
- **Rounding:** `fx_mul` and `fx_div` round toward zero (they divide by `FX_ONE`, like C integer division).
  Use `floor_shift` / `fx_floor` when you need rounding down. Never right-shift a negative number directly.
- **Angles:** 65,536 steps per turn in a `uint16_t`, with `fx_sin` / `fx_cos` from ow-core (a 1,024-step table).
  The pack's 4,096 steps per turn is replaced by this.
- **No floating point** in any game's `core/` or in ow-core. Each repo's `make test` runs a float guard.
- **Check numbers:** every game prints at least one check number from its tests (Voxel-X `9D79E90B` and
  sim `691A7E23` since 1.9.8 (`D4177FCF` in 1.9), Unit-X `b8176368`; ow-core's own `ui check: 6FD992D3` and `audio check: 37D9D1FE`).
  A change that moves one is a behaviour change and has to be called out.
- **Spend work units, not clock time.** Background jobs (lighting, meshes, saving) get a budget of work units a
  frame (`OwBudget`), never "until 4 ms have passed", so the same machine does the same work and a slow frame
  can't starve them. The first job always runs.
- **The simulation steps at a fixed rate** (`OwTick`), capped after a stall, and holds one step instead of
  racing to catch up when the world under the player isn't ready.
- **Two kinds of random.** The simulation draws from its own saved sequence (`ow_rng_next`). Decoration (rain,
  sparkles, pitch wobble) uses a seed hash (`ow_hash32`), so adding a raindrop never changes the game.
- **Presentation never reaches the simulation.** Sounds, shakes, toasts and particles are events the front end
  reads; they are never saved and never go into a check number.
- **A new field joins a check number only once it can be non-zero**, so adding it doesn't move every game's
  check number on the day it arrives.

## 2. Drawing on the DSi
- **Vertex range:** the DS stores vertices as `v16`, which is 4.12 fixed point, so every vertex must stay
  between -8.0 and +7.999. The pack's plus or minus 4 is wrong.
- **How to stay inside it:** keep meshes in small local pieces (a block, a section, a room) and move each piece
  into place with the matrix, rather than sending world coordinates. Each game picks its own world-to-`v16`
  scale and writes it at the top of its DS front end (Voxel-X: one block = 1,024; Unit-X: world / 8).
- **Budget:** the hardware holds 2,048 triangles or 6,144 corners a frame, whichever fills first. A game made of
  four-sided faces (Voxel-X) fills the corners first, at 1,536 faces. Aim for 1,700 triangles or fewer, or 1,386 faces.
- **Colour:** palettes and vertex colours are 15-bit BGR555 (`RGB15` on the DS). The PC converts from the same values.

## 3. Files
- **Byte order:** everything on disk is little-endian, written with ow-core's `ow_bytes.h` helpers,
  never by writing a struct straight to disk.
- **Crash-safe saves:** saves go through ow-core's record log (`ow_log`), so a power cut leaves either
  the old save or the new one, never a broken mix. Tests cut the power at every byte.
- **Shared header:** a new shared file starts with 16 bytes: magic (4 bytes), version (u32), total size
  in bytes (u32), and a CRC-32 of every byte after the header (u32). Files that already exist and are
  already crash-safe keep their own layout (Voxel-X worlds, ow-core replays).
- **Old saves keep loading.** Saved block and item ids go through a name palette, and new fields are added as
  optional trailing fields with a default, so a file from an older version opens in a newer one. One exception,
  decided Dec 30, 2026: Voxel-X worlds from before 1.9.8 won't be converted. They stay on the card untouched, and
  worlds from 2.0 on open in every later version.
- **Settings files** are plain `key=value` lines through `ow_kv`: every value is range-checked on load, keys a
  build doesn't know are kept, and saving writes a temporary file and renames it over the old one.
- **`city.owc` is 3,600 bytes.** The spec's 3,584 doesn't match its own layout. Its first 16 bytes are the
  shared header above (magic `OWC1`); the rest of the spec's 64-byte save header follows it.
- **Extensions:**

| File | Extension | Used by |
| --- | --- | --- |
| City save | `city.owc` | Civil-Cities-X |
| Garage (cars) | `garage.owg` | Civil-Cities-X, Civil-Auto-X |
| Profile | `profile.owf` | every game |
| Fighter save | `spar.ows` | Spar-X |
| Map | `.owm` | every game with maps |
| Voxel world | `level.oww` with `.orr` region files | Voxel-X |
| Replay or ghost | `.orp` | Voxel-X and Unit-X now, Civil-Auto-X next |

`.owg` belongs to the garage. Ironfall saved its best ghost as `best.owg` before Dec 24, 2026; it is now
`best.orp`, and an old one is still read once.

## 4. Code layout
- **ow-core lives in the Studio-X repo** (`ow-core/`). Each game keeps a pinned copy in its own `ow-core/`
  folder, refreshed with its `tools/sync-ow-core.sh /path/to/Studio-X`, then proves with `make test` that its
  check numbers didn't move. Fix ow-core here, not in a game's copy.
- A game's `core/` is C99 with no OS, OpenGL or DS headers. Windows and DSi code goes in its front ends, which
  use ow-core's `plat/ow_win.c` and `plat/ow_nds.c` for the window, input, clock and SD folder.
- **One fixed BlocksDS version everywhere:** `skylyrac/blocksds:slim-v2.0.2`, in every repo's GitHub checks and on any
  computer that builds. Move it in every repo at the same time, on purpose, never through `slim-latest`.
- **A game with heavy scenes in Studio X plays them on every push** (`studio/tools/heavy.sh`, as in Voxel-X's `build.yml`).
- Every repo's GitHub checks run the tests, the float guard and the check numbers, and build the Windows
  `.exe` (MinGW) and the DSi `.nds` (official BlocksDS, DSi mode with 16 MB). A game can call Studio-X's
  `.github/workflows/ow-game.yml` to do all of that the same way.
- **Shared pieces from ow-core first:** menus (`ow_ui`), sound (`ow_synth`, `ow_mix`, `ow_song` and the plat
  sound layers), the controller (`ow_pad`, `plat/ow_win_pad.c`) and settings (`ow_kv`) come from ow-core, so
  every game looks, sounds and controls alike. All music and sound is our own, made in code; never another
  game's.
- **The DSi is the target**, not the original DS: hot loops avoid divides (no fast divider), timers 0 and 1
  belong to `ow_nds_boot`, and timers 2 and 3 to sound.
- Work happens on a branch and reaches `main` only after Mason says yes.
