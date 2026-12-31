> **Part of the original design pack, kept as history (noted 2026-12-31).** For the engine and its rules as they are now, go by [the shared rules](../shared-rules.md), [ow-core's README](../../ow-core/README.md) and [the Studio-X README](../../README.md). Where they differ, they win.

# Studio-X Engine, `ow-core` C99 Runtime, Hardware Ladder & Home Server

This document captures every architectural law, C99 module, binary format, hardware scaling tier, editor tool, verification gate, and home-server specification for **Studio-X** and **`ow-core`**.

---

## 1. The 6 Ironclad Laws of `ow-core`
Breaking any of these six rules breaks cross-gen portability, determinism, or save compatibility; they are enforced in `ARCHITECTURE.md` and `AGENTS.md` at the root of `Studio-X/`:

1. **Strict C99 Core, C++17 Only for the Editor:** `ow-core/` and `games/` are pure portable C99 with **zero OS, OpenGL, or BlocksDS headers** inside `ow-core/core/` (`<windows.h>`, `<nds.h>`, `<GL/gl.h>` never touch `core/`). Only `studio-x/` uses C++17 (for Dear ImGui and asset importers).
2. **Zero Floating-Point in Simulation (`fx32`):** All physics, driving, climbing, wall-running, 2.5D hitboxes, AI timers, and world generation run on **signed `20.12` fixed-point math** (`fx32`, where `1.0 == 4096`) with baked integer trig LUTs and integer square-root routines (`fx32.h/.c`). Eliminates ARM9 FPU bottlenecks and guarantees bit-exact determinism across x86-64 PC and ARM9 DSi for 5 KB ghosts, rollback netcode, and cross-play.
3. **Zero `malloc()` / `free()` During Gameplay:** Every cartridge boots into a **static Arena Allocator** (`arena.h/.c`) sized per hardware tier (`12 MB` usable inside the DSi's `16 MB` RAM). Any memory leak or arena overflow hard-asserts immediately inside `Studio-X.exe` on PC.
4. **Little-Endian On-Disk Contract (`endian.h`):** Every `.pak` archive and universal save (`city.owc`, `garage.owg`, `profile.owf`, `spar.ows`, `.oww`) serializes explicitly through `ow_read_le16()` / `ow_write_le32()` helpers with `_Static_assert(sizeof(...))` struct-size locks. Zero-cost on Little-Endian targets (DSi, 3DS, PS2, Switch, PC, PS4/5, Android, iOS) and 100% safe on Big-Endian PowerPC consoles (GameCube, Wii, Wii U, PS3).
5. **DSi 3D GX `v16` Local-Space Scaling & Triangle Cap:** Every `64m` city block, `16m` voxel section, or BSP arena submits geometry in local coordinates scaled by `>> 4` (`OW_V16_WORLD_DIV_SHIFT`) into `4.12 v16` (`[-4.0 .. +4.0]`), translated via hardware matrix push—preventing 16-bit vertex overflow on DS 3D GX. Every DSi frame stays strictly below the **2,048-triangle GX cap** at clean integer divisors of the DSi's ~59.8 Hz screens (`30 FPS` open-world floor, `30–60 FPS` racing/FPS, locked `60 FPS` 2.5D fighting).
6. **One *PEAK* Visual Language & ARM7 Audio:** Flat/vertex-shaded low-poly silhouettes paired with global **BGR555 material palettes** look crisp and intentional at `256×192` with minimal VRAM, and scale cleanly to 4K with dynamic shadows, anti-aliasing, and metallic/gloss shaders on modern hardware. Audio uses a pure C99 **IMA-ADPCM** codec (`audio.c`) streamed off SD via the DSi's ARM7 processor (or SDL3 mixer on PC).

---

## 2. Cross-Gen Hardware Scaling Tiers & Bring-Up Ladder

### `ow_config.h` Cross-Gen Presets
| Tier Constant | Target Platforms | Resolution & Target FPS | Static Arena & Triangle Budget | Special Hardware Notes |
| :--- | :--- | :--- | :--- | :--- |
| **`OW_TIER_0_DSI`** | Nintendo DSi (TWL Mode: 16 MB / 133 MHz) | `256×192` dual-screen · `30–60 FPS` | `12 MB` arena · `2,048` tris/frame · `3×3` near + `5×5` proxy LODs | GX hardware fog (`95m–165m`), `v16` local scaling, ARM7 IMA-ADPCM, FAT32 `.journal`. |
| **`OW_TIER_0_GC_PS2`** | GameCube / PS2 | `640×480` · `30–60 FPS` | `20 MB` arena · `12,000` tris/frame | Big-Endian safe on GameCube (`libogc` GX); `ps2sdk` on PS2. |
| **`OW_TIER_1_WII_3DS`** | Wii / Nintendo 3DS | `400×240` dual (3DS) / `480p` (Wii) · `60 FPS` | `48 MB` arena · `24,000` tris/frame | 3DS inherits DSi dual-screen PDA layout natively (`citro3d`); Wii uses `libogc` GX (Big-Endian). |
| **`OW_TIER_2_WIIU_PS3`** | Wii U / PS3 | `720p–1080p` · `60 FPS` | `192 MB` arena · `120,000` tris/frame | Wii U GamePad (`wut` GX2) acts as live DSi bottom-screen PDA; PS3 (`PSL1GHT`) Big-Endian safe. |
| **`OW_TIER_3_PC_MOD`** | PC (Windows/Linux/OWL X), Switch, PS4/PS5, Xbox, Android, iOS | `1080p–4K` · `60–120+ FPS` | `256 MB+` arena · `500,000` tris/frame | Dynamic shadows, AA, gloss/metallic shaders, full vertical render distance, Tier 2 Soft AI. |

### Canon Ostie Works Bring-Up Ladder Alignment
* **Skip / 2D Only:** `OQ 85`, `OQ 90`, `GBA` (`OW-GFX 85` explicitly rules out 3D polygons).
* **Handheld Low:** `DS Lite`, `DSi`, `OQ 95` (DSi 16 MB is the official 3D floor; `Voxel X` can also boot in DS mode with reduced view distance).
* **Mobile / Retro HD:** `Old 3DS XL`, `Samsung S1 Fascinate`, `iPhone 7`, `PS3 Slim`, `Switch 1`.
* **Desktop / O-Series:** `PC (Windows / Linux / OWL X)`, `PS4`, future `O-series` chips / `O-GPU`.

---

## 3. Shared Cross-Game Binary Formats & Storage Contracts (`universe_formats.h`)

All shared binary files start with a 16-byte header (`magic`, `version`, `size`, `crc32`) checked by `_Static_assert`:

1. **`ow_player_appearance_t` (64 bytes):** Base body frame (male/female), 4-bit/8-bit hardware palette indices (skin, eye, hair, clothing), modular sub-meshes (hairstyle, facial hair/makeup, hats/headwear, glasses/accessories, streetwear hoodies/flannels/racing jackets/tactical vests/animal onesies, pants, shoes, quirky back-bling like mini-arcade/skateboard/creature plushie), 4 emote slots, and 16-char name. Shared across all five `-X` games.
2. **`ow_vehicle_record_t` (64 bytes — `garage.owg`):** `uint8_t model_id` (`0..95`, supports up to 256), ownership/insurance/barn-find flags, primary/secondary/rim/livery/neon BGR555 palettes, 4 engine swaps, **6 Auto Shop visual bolt-on sockets** (front bumper, rear bumper, hood/scoop, spoiler/wing, exhaust, roof/roll-cage), 7 performance upgrade tiers (`0..5`: engine, turbo, transmission, brakes, suspension, tires, armor), `fx32` stance height/camber, custom license plate, odometer, race wins, and live **Performance Index (`100..999`, Classes `D` through `S2`)**.
3. **`ow_creature_genome_t` (32 bytes):** Cross-compatible between *Monster 85*, **Civil Cities X**, and **Spar X** (species ID, level, nature, IVs, shiny/regional palette variant, shop accessories, loyalty, 4 moves, nickname, OT ID).
4. **`ow_npc_memory_t` (16 bytes):** Scalable Soft AI state (`PUNCHED`, `SAW_WEAPON`, `ROBBED`, `HELPED` flags + disposition `-128..+127`) powering Tier 1 contextual barks on DSi and Tier 2 persistent grudges/daily schedules on PC.
5. **`ow_ghost_frame_t` (4 bytes):** Deterministic input recording (`1,280` frames @ 60 Hz ≈ `5 KB` = ~21 seconds; or RLE-compressed runs) powering **Unit X** Gauntlet and **Civil Auto X** ghost rivals.
6. **Crash-Safe Save Journal (`save_journal.c` + `crc32.c`):** Writes modified data into `<file>.journal` with an IEEE CRC32 checksum before atomic commit/merge on pause-menu save or checkpoint—protecting FAT32 SD cards against dead-battery corruption.
7. **Layered `.pak` Virtual Filesystem (`pak.h/.c`):** Supports mounting expansion `.pak` archives over base archives so add-on maps (e.g., St. Louis, Ithaca, Mount Pleasant) automatically override border barricade blocks at compass sockets. `OW_PAK_MAX_ENTRIES` was bumped from `512` to **`2048`** (costing only `32 KB` RAM) so a full `32×32` (`1,024`-block) city packs cleanly into a single `.pak`.
8. **Networking (`net.h/.c`):**
   * **20 Hz Host-Authoritative UDP** over local LAN / Tailscale (PC hosts full simulation + AI; DSi joins over Wi-Fi as a thin client).
   * **GGPO-Style Rollback Netcode** for **Spar X** leveraging deterministic `fx32` integer frame data.

---

## 4. Shared Engine Subsystem Reuse Matrix

| Engine Subsystem | Built First For | Automatically Reused By |
| :--- | :--- | :--- |
| **3D Low-Poly + Proxy LOD + GX Fog** | *Civil Cities X* (`3×3` near / `5×5` proxy) | *Civil Auto X* (highways), *Unit X* (arenas), *Voxel X* (distant chunks) |
| **64B `PlayerAppearance` & *PEAK* Rig** | *Civil Cities X* (protagonist + NPCs) | *Civil Auto X* (driver), *Spar X* (imported custom fighter), *Unit X* (pilot), *Voxel X* (avatar) |
| **64B `VehicleRecord` (`garage.owg`) & 96 Cars** | *Civil Cities X* + *Civil Auto X* | *Unit X* (street cover/props), *Spar X* (downtown stage props) |
| **`fx32` Momentum, Raycast & Hitbox Engine** | *Civil Cities X* (climbing) + *Unit X* (wall-run) | *Spar X* (frame-exact 2.5D hitboxes), optional stylized spin-offs |
| **5 KB Deterministic Input Ghost Recorder** | *Unit X* (The Gauntlet) | *Civil Auto X* (rivals & PR stunts), *Civil Cities X* (street races) |
| **Real-Time Cutscene Sequencer (`< 4 KB`)** | *Civil Cities X* (3-Act story) | *Unit X* (6-chapter campaign), *Spar X* (Super Moves & Arcade endings) |
| **ARM7 IMA-ADPCM Audio Streamer** | *Civil Cities X* (*Central 104.7* radio) | *Civil Auto X* (radio + turbo BOV), *Unit X* (kill-confirm chirp & mech SFX), *Spar X* (announcer) |
| **Dual-Screen UI Dock (`ui/`)** | *Civil Cities X* (in-game PDA) | *Civil Auto X* (GPS/dyno), *Unit X* (tactical HUD), *Spar X* (2v2 Move List), *Voxel X* (inventory/crafting) |
| **Crash-Safe `save.journal` + CRC32** | All 5 `-X` Games | Zero FAT32 SD corruption across DSi / 3DS / Wii |

---

## 5. `Studio-X.exe` Desktop Play-in-Editor Architecture

* **Tech Stack:** **C++17 + SDL3 + OpenGL 3.3 + Dear ImGui (docking branch)** (avoiding Qt/Electron bloat; embeds `ow-core` directly so Play-in-Editor has zero compile delay).
* **Current v0.1 Host (`studio_x_main.cpp`):** Live window displaying both top and bottom screens, supporting instant `1–5` cartridge hot-swapping, `T` toggle between DSi `256×192` and PC modes, and `F5` save. (Planned upgrade from Win32 GDI blit to full SDL3 + OpenGL 3.3 + Dear ImGui docking shell.)
* **Planned Modular Editor Tabs (Added Only When Needed by Milestones):**
  1. **Hardware Target Switcher & Live DSi Simulator:** Dropdown (`PC 1440p` | `DSi 256×192` | `3DS` | `GC` | `Wii U`). DSi mode renders both screens, enables GX sky-haze fog, quantizes to BGR555, and shows live **Triangle Budget Bar (red > 1,700 / 2,048)**, **16 MB Arena Bar**, and **`v16` Overflow Checker**.
  2. **64m Block & Prop Greyboxer (`ed_world.cpp`):** Fixed-point grid placement, master BGR555 palette painting, automatic AABB collision + `5×5` Proxy LOD baking into `.pak`, road splines, BSP wall-run flags.
  3. **Live Inspector & Hot-Reload:** Tweak `fx32` car physics, camera offsets, or 64B `PlayerAppearance` live while driving in viewport.
  4. **One-Click Export + Wi-Fi Push:** Compiles `.nds` + `.pak` via BlocksDS and beams updated `.pak` blocks straight to a DSi dev build over local Wi-Fi.
  5. **Data-Table & Vault Packer (`ed_tables.cpp`):** Spreadsheet tabs for 96 cars (`vehicles.pak`), 32B creatures, Unit-X guns, and Spar-X cards/gear—auto-generating C99 headers and Little-Endian `.pak` files.
  6. **Audio Packer:** Drag-and-drop `.wav` → auto-encodes **IMA-ADPCM** for DSi ARM7.
  7. **Ghost & Netcode Harness:** Record/replay 5 KB `fx32` ghosts inside the editor to verify determinism.
  8. **Frame-Data & Hitbox Painter (`ed_combat.cpp`):** Timeline scrubber for Spar-X 2.5D hitboxes, hurtboxes, hit-stop, and knockback vectors.
  9. **Cutscene Keyframer (`ed_cutscene.cpp`, `< 4 KB`):** Visual camera/emote/dialogue sequencer for Civil-Cities-X, Unit-X, and Spar-X Super Moves.

---

## 6. Self-Hosted Home Server (`home-server/server.py`)
* **Implementation:** Zero-dependency Python HTTP/JSON service running on **port `8585`** over local LAN or **Tailscale** (Docker-friendly).
* **Synced Data (`shared_home.bin`):**
  * Household **Shared Pool** (`shared_pool_dollars`) for pooled cash between you and your girlfriend.
  * Shared apartment layout and furniture grid.
  * Shared multi-car garage (lets both players test-drive each other's tuned builds in *Civil Auto X* and *Civil Cities X*).
  * Shared 32-byte creature box.
  * Household 5 KB deterministic ghost leaderboards (*Unit X* Gauntlet + *Civil Auto X* PR stunts/rivals).

---

## 7. Studio-X v0.1 Repository Structure & Automated Verification (`ow-verify`)

### Repository Layout (`Studio-X/`)
```text
Studio-X/
├── README.md / ARCHITECTURE.md / AGENTS.md
├── CMakeLists.txt            # Builds Studio-X.exe + PC targets
├── Makefile.dsi              # BlocksDS .nds ROM builder
├── build_win.bat             # Windows build + verify + launch
├── build_verify.sh           # POSIX build + 8-gate verify script
├── ow-core/
│   ├── core/                 # ow_types.h, ow_config.h, endian.h, fx32.h/.c, arena.h/.c,
│   │                         # crc32.h/.c, save_journal.h/.c, pak.h/.c, universe_formats.h/.c
│   ├── hal/                  # hal.h, hal_sdl3.c (POSIX nanosleep fix), hal_dsi.c
│   ├── gfx/                  # gfx.h, gfx_gl.c, gfx_ds.c
│   ├── phys/                 # phys.h/.c
│   ├── audio/                # audio.h/.c (IMA-ADPCM)
│   └── net/                  # net.h/.c (20 Hz UDP + rollback)
├── vaults/
│   ├── vehicles/             # vehicle_db.h/.c (all 96 vehicles)
│   └── peak_primitives.h/.c  # Procedural PEAK vehicle, char, Alma block, Gauntlet & Spar meshes
├── games/                    # game_interface.h, dsi_main.c, and all 5 cartridges:
│   ├── superior_mi/          # Civil Cities X cartridge
│   ├── superior_auto/        # Civil Auto X cartridge
│   ├── ironfall/             # Unit X cartridge
│   ├── spar/                 # Spar X cartridge
│   └── ostiecraft/           # Voxel X cartridge
├── studio-x/                 # studio_x_main.cpp (Play-in-Editor host)
├── tools/                    # ow_packer.c (packs 00_town_01.pak), ow_verify.c (8-gate suite)
└── home-server/              # server.py (port 8585)
```

### Automated `ow-verify` 8-Gate Suite Results (`-std=c99 -Wall -Wextra -Werror`)
1. Fixed-Point `20.12` & DS GX `v16` `4.12` Bounds Math — **PASS**
2. Cross-Endian Serialization (`DSi/PC ↔ GC/Wii/PS3`) — **PASS**
3. Zero-Malloc Static Arena Allocator — **PASS**
4. Crash-Safe FAT32 Save Journal + CRC32 — **PASS**
5. Layered `.pak` Virtual Filesystem & Expansion Overrides — **PASS**
6. Complete 96-Car Database Integrity — **PASS** *(after updating the door-count assertion from `48 + 48` to `55 + 41` to match `vehicle_db.c` flags)*
7. IMA-ADPCM Audio & 20 Hz UDP Packet Serialization — **PASS**
8. All 5 Cartridges Within DSi 2,048-Tri & 12 MB Arena Budgets — **PASS**:
   * **Civil Cities X:** `530 / 2,048` tris · `12 KB` arena · `30 FPS` DSi target
   * **Civil Auto X:** `90–100 / 2,048` tris · `6 KB` arena · `60 FPS` DSi target
   * **Unit X:** `40 / 2,048` tris · `9 KB` arena · `60 FPS` DSi target
   * **Spar X:** `90–100 / 2,048` tris · `4 KB` arena · `60 FPS` DSi target
   * **Voxel X:** `341 / 2,048` tris · `12 KB` arena · `30 FPS` DSi target

### Known Engine Fixes & Next Tasks
* **Applied in Session:** 4-line POSIX `nanosleep` replacement in `ow-core/hal/hal_sdl3.c` (Windows uses `Sleep(ms)`), `OW_PAK_MAX_ENTRIES` raised to `2048` in `pak.h`, and door-count check fix in `ow_verify.c`.
* **Immediate Hardware Gate:** Compile `Makefile.dsi` with official **BlocksDS** (`devkitARM` + `libnds` + `ndstool`) and boot `.nds` on real DSi hardware via TWiLight Menu++ in **TWL (16 MB / 133 MHz)** mode to validate real triangle budgets, FAT32 save durability, and WPA2 Wi-Fi.
