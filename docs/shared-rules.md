# Studio-X shared rules

One page of rules every X-line game follows (Voxel-X, Unit-X, Civil-Cities-X, and later Civil-Auto-X and Spar-X).
They settle the places where the design pack in `docs/ow-categories/` disagreed with itself or with the code.
Where this page and the design pack differ, this page wins. Written Dec 16, 2026.

## 1. Numbers
- **Fixed point:** `fx32` is 20.12 (`FX_ONE` = 4096), from `ow-core/ow_fx.h`. Games never define their own.
- **Rounding:** `fx_mul` and `fx_div` round toward zero (they divide by `FX_ONE`, like C integer division).
  Use `floor_shift` / `fx_floor` when you need rounding down. Never right-shift a negative number directly.
- **Angles:** 65,536 steps per turn in a `uint16_t`, with `fx_sin` / `fx_cos` from ow-core (a 1,024-step table).
  The pack's 4,096 steps per turn is replaced by this.
- **No floating point** in any game's `core/` or in ow-core. Each repo's `make test` runs a float guard.
- **Check numbers:** every game prints at least one check number from its tests (Voxel-X `F6CF6C72` and
  sim `28D56535`, Unit-X `c98e505e`). A change that moves one is a behaviour change and has to be called out.

## 2. Drawing on the DSi
- **Vertex range:** the DS stores vertices as `v16`, which is 4.12 fixed point, so every vertex must stay
  between -8.0 and +7.999. The pack's plus or minus 4 is wrong.
- **How to stay inside it:** keep meshes in small local pieces (a block, a section, a room) and move each piece
  into place with the matrix, rather than sending world coordinates. Each game picks its own world-to-`v16`
  scale and writes it at the top of its DS front end (Voxel-X: one block = 1,024; Unit-X: world / 8).
- **Budget:** under 2,048 triangles a frame is the hardware cap; aim for 1,700 or fewer.
- **Colour:** palettes and vertex colours are 15-bit BGR555 (`RGB15` on the DS). The PC converts from the same values.

## 3. Files
- **Byte order:** everything on disk is little-endian, written with ow-core's `ow_bytes.h` helpers,
  never by writing a struct straight to disk.
- **Crash-safe saves:** saves go through ow-core's record log (`ow_log`), so a power cut leaves either
  the old save or the new one, never a broken mix. Tests cut the power at every byte.
- **Shared header:** a new shared file starts with 16 bytes: magic (4 bytes), version (u32), total size
  in bytes (u32), and a CRC-32 of every byte after the header (u32). Files that already exist and are
  already crash-safe keep their own layout (Voxel-X worlds, ow-core replays).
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
| Replay or ghost | `.orp` | Voxel-X now, Unit-X and Civil-Auto-X next |

`.owg` belongs to the garage. Ironfall still saves its best ghost as `best.owg`, so its next change renames
that to `best.orp`.

## 4. Code layout
- **ow-core lives in the Studio-X repo** (`ow-core/`). Each game keeps a pinned copy in its own `ow-core/`
  folder, refreshed with its `tools/sync-ow-core.sh /path/to/Studio-X`, then proves with `make test` that its
  check numbers didn't move. Fix ow-core here, not in a game's copy.
- A game's `core/` is C99 with no OS, OpenGL or DS headers. Windows and DSi code goes in its front ends, which
  use ow-core's `plat/ow_win.c` and `plat/ow_nds.c` for the window, input, clock and SD folder.
- Every repo's GitHub checks run the tests, the float guard and the check numbers, and build the Windows
  `.exe` (MinGW) and the DSi `.nds` (official BlocksDS, DSi mode with 16 MB).
- Work happens on a branch and reaches `main` only after Mason says yes.
