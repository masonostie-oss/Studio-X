# Ostie Works & Studio-X: Master Roadmap, Verification Gates, Failure Modes & Artifact Inventory

This document consolidates the game-driven engine milestones (`M0–M6`), Studio-X editor phases, the unified 7-repository execution plan, anti-failure guardrails, cross-project verification checklists, and a complete inventory of all artifacts and prototypes generated across both chats.

---

## 1. The Game-Driven Studio-X Master Build Plan (`M0 → M6`, Weeks 1–32+)
Respects `Board.md`'s **"One at a time"** rule—never build editor UI in a vacuum; every new Studio-X tab is added strictly when the current milestone's vertical slice requires it:

| Milestone | Timeline | Engine & Studio-X Additions | Playable Vertical Slice | Pass / Fail Exit Gate |
| :--- | :--- | :--- | :--- | :--- |
| **M0 — Iron Skeleton** | Weeks 1–3 | `fx32.h`, `arena.c`, `endian.h`, `save_journal.c`, `hal_sdl3.c`, `hal_dsi.c`, `gfx_gl.c`, `gfx_ds.c` (`v16` scaling + BGR555), `ow_config.h` (Tiers 0–3, 30/60 FPS VBlank). | One C99 demo compiling to both `.exe` and `.nds` (flat-shaded ground plane + spinning *PEAK* box + camera). | Boots on both PC & DSi with CRC32 save round-trip. |
| **M1 — Studio-X v0.1 + *Civil Cities X*** | Weeks 4–9 | Embed `ow-core` in `Studio-X.exe` (Dear ImGui), **Live DSi Preview** (`256×192`, GX fog, tri/RAM/`v16` bars), **64m Block Greyboxer**, **Wi-Fi Push to DSi**, `garage.owg` v1. | `3×3` Wright × Superior Alma slice: 64B character creator, 3-mode camera, *PEAK* climbing, 6 starter cars, 1 interior template, `city.owc` + `garage.owg`. | Drive Superior St, enter Macro Center, climb roof, save on DSi, load identical state on PC (`30+` DSi / `60+` PC). |
| **M2 — Studio-X v0.2 + *Unit X*** | Weeks 10–15 | BSP/wall-run flags, **5 KB deterministic ghost recorder**, **ARM7 IMA-ADPCM audio pipeline**, **20 Hz Host-Authoritative UDP** cross-play. | **The Gauntlet** (1 `.owm` room, wall-run, slide-hop, double-jump, Carbine, dummies, ghost) + basic `UNIT-85` drop test. | Record Gauntlet on PC → copy 5 KB ghost to DSi SD → DSi replays with **zero desync**. |
| **M3 — Studio-X v0.3 + *Spar X*** | Weeks 16–20 | **Combat & Frame-Data Inspector** (ImGui hitboxes/hurtboxes/hit-stop), **Data-Table Editor**, **GGPO rollback netcode**, cross-save sniffing. | 2.5D *Wright × Superior* stage, classic MK physical controls (2v2 tag/assist), 4 fighters (imported `city.owc` avatar, Rico, Pilot, Solari), cards & 3 Gear slots. | **Locked 60 FPS on DSi**, auto-imports custom *Civil Cities X* look, smooth PC ↔ DSi Wi-Fi match. |
| **M4 — Studio-X v0.4 + *Civil Auto X*** | Weeks 21–26 | **Road Spline & Terrain Editor**, **Auto Shop 6 Bolt-On Sockets**, live **PI (`D–S2`) calculator**, **96-Car Vault (`vehicles.pak`)**. | All 96 vehicles (12 brands × 8) + first Tri-City Festival quadrant (Hub, Dunes, Bridge/Overpass), Speed Traps, Drift Zones, Winter/Summer toggle. | Tune/paint car in *Civil Auto X* → save `garage.owg` → boot *Civil Cities X* → exact tuned car parked in Alma garage. |
| **M5 — Voxel Subsystem + *Voxel X*** | Weeks 27–32 | `16×16×16` cubic section streamer (`5×5×5` DSi bubble / full height PC), **greedy mesher** (8B packed vertices), `.oww` RLE/LZ4 delta saves. | Playable *Voxel X* world with curated 256-block roster, block dig/place, BFS lighting, unified `.oww` saves. | Bit-exact PC ↔ DSi world round-trip with zero conversion. |
| **M6 — Full Content, Home Server & Multi-Console Ports** | Ongoing | **Cutscene Keyframer (`< 4 KB`)**, **Home Server Docker** (`shared_home.bin` + ghost leaderboards), **Hub Launcher**, thin `hal_` + `gfx_` console wave. | Full `32×32` Alma + `.pak` add-ons (St. Louis, Ithaca, 4× Mt. Pleasant), 3-Act story, Soft AI, 32B creatures, *Central 104.7* radio, *Unit X* 6-chapter campaign. | Roll out consoles 1 pair at a time: **3DS → Switch/Android/iOS → GC/Wii (`libogc`) & Wii U (`wut` GX2 GamePad PDA) → PS2 (`ps2sdk`) / PS3 (`PSL1GHT`) / PS4/PS5/Xbox**. |

---

## 2. Five Failure Modes & Built-In Engineering Guardrails

1. **Engine-First Paralysis** *(months on editor UI, zero playable games)* → **Guardrail:** Studio-X only gains a new panel when the active milestone's game literally needs it.
2. **DSi Regression Drift** *(building PC-only for months until DSi is 5 MB over RAM and 8 FPS)* → **Guardrail:** Every commit/milestone compiles **both `.exe` (CMake) and `.nds` (BlocksDS)**, and Studio-X's Live DSi Preview flags triangle (`>1,700 / 2,048`), RAM, and `v16` violations in real time.
3. **Asset Format Churn** *(editing a struct in Civil Auto X breaks Civil Cities X saves)* → **Guardrail:** Every shared binary starts with a 16-byte header (`magic`, `version`, `size`, `crc32`) locked by `_Static_assert`.
4. **96-Car Art Bottleneck** *(sculpting 96 cars before the game is fun)* → **Guardrail:** Build **6 parametric base chassis templates** (hatch, sedan, coupe, pickup, SUV, exotic) + 6 modular sockets + BGR555 palettes; ship 6–12 cars in M1, scale to 96 in M4.
5. **Big-Endian Surprise Later** *(raw `fread(&struct)` scrambles integers on GC/Wii/Wii U/PS3)* → **Guardrail:** Enforce `ow_read_le16`/`ow_write_le32` in M0's `endian.h` from line 1.

---

## 3. Unified 7-Repository Execution Plan (Post-Audit Action Order)

### Phase 0 — Repo Consolidation & Real-Hardware Baseline (Immediate)
1. Push verified `Studio-X/` (with `nanosleep` fix, `OW_PAK_MAX_ENTRIES = 2048`, and `55+41` door check fix) to `Studio-X` repo as single upstream source of truth.
2. Drop each finalized `GDD.md` into its matching repo root (`Civil-Cities-X`, `Civil-Auto-X`, `Unit-X`, `Spar-X`, `Voxel-X`, `Supers-Rise`).
3. Link `Studio-X` into all five `-X` repos via `../Studio-X` or `deps/Studio-X` git submodule.
4. Install official **BlocksDS** (`devkitARM`, `libnds`, `ndstool`) and **MinGW-w64** (`x86_64-w64-mingw32-gcc`) on Windows PC; compile and boot `superior_mi.nds` and `OstieCraft.nds` on **real Nintendo DSi hardware** (TWiLight Menu++ in TWL 16 MB / 133 MHz mode) to lock real triangle limits, FAT32 save durability, and WPA2 Wi-Fi.

### Phase 1 — Stabilize the Two Most Advanced Playable Prototypes
1. **Supers Rise (`ProtocolZero_Stage15.exe`):** First human playtest on RTX 4070 PC, tune `tuning.ini`, add pause/settings menu + lock-on camera + enemy pathfinding + layered audio, split single-TU headers into `.cpp` units, begin Act 2 (Missions 5–7).
2. **Voxel X (`OstieCraft` M4.3 → M4.4):** Compile `wip/save-v2/` (`r.<x>.<z>.orr` + `level.oww`), re-measure DSi RAM after 16-bit block ID bump (`+4 KB/section`), pass 100,000-section power-cut test, verify `sim digest: CBB33C77` on DSi, then start **M5 Survival Core**.

### Phase 2 — Unify Civil Cities X, Civil Auto X & Unit X on `ow-core`
1. **Civil Cities X:** Complete `spec-rewrite` merge onto `ow-core` (fixing 3,600B `city.owc`, `creature_tick` duplicate flee, 30 FPS DSi pacing), finish `32×32` Alma base map (`00_alma_base.pak`), pocket interiors (`Y = -100`), police chases, Soft AI, 32B creatures, *Central 104.7 FM* ADPCM radio, and 3-Act Sterling Vance campaign.
2. **Civil Auto X:** Tune per-chassis grip/slip/gears across all 6 templates, build `64×64` Tri-City Festival (`00_tricity_festival.pak`), wire PR Stunts, 6 Barn Finds, *Tri-City Goliath*, and full Auto Shop dyno UI syncing `garage.owg`.
3. **Unit X:** Rebase `ironfall` Gauntlet physics onto `ow-core` (`4096` angles, `>> 4` `v16` scale, `profile.owf`), fix 33-tick wall-run drop & DS fixed-point `glTranslate3f32`, build DSi Stylus Aim Pad + HUD, modular `UNIT-85` mech, Rodeo/Auto-Mech, remaining 7 guns, 3 tacticals, Frontier Defense co-op, and 6-chapter campaign.

### Phase 3 — Spar X, Layered Map Add-Ons, Home Server & Multi-Console Ports
1. **Spar X:** Implement full integer frame-data/hitbox/hurtbox state machine, specials, 3-bar Super Moves, full card/Gear tables, Arcade/Survivor/Challenge ladders, and `fx32` GGPO rollback at locked 60 FPS on DSi.
2. **Civil Cities X `.pak` Expansions:** Ship sequentially—**St. Louis (`01_st_louis.pak`)** → **Ithaca (`02_ithaca.pak`)** → **4× Mount Pleasant (`03_mt_pleasant_[nw|ne|sw|se].pak`)**.
3. **Home Server & Console Expansion:** Deploy `home-server/server.py` (port `8585`) on LAN/Tailscale, upgrade `Studio-X.exe` from Win32 GDI to full SDL3 + OpenGL 3.3 + Dear ImGui docking shell, and ship console `hal_`/`gfx_` backends along the hardware ladder.

---

## 4. Master Verification Gates Summary
* **`Studio-X` (`ow-verify`):** 8/8 automated C99 gates passing (`-std=c99 -Wall -Wextra -Werror`) covering `fx32`/`v16`, cross-endian, static arena, `.journal`+CRC32, `.pak` overrides, 96-car DB, ADPCM/UDP, and all 5 cartridges inside DSi 2,048-tri / 12 MB budgets.
* **`Voxel X` (`make test`):** Float guard + `sim digest: CBB33C77` + `self-check hash: F6CF6C72` + 356-case power-cut test (upgrading to 100,000-section test in M4.4) + SD-card PC ↔ DSi round-trip.
* **`Civil Cities X`:** `tests/test_determinism.c` 1,000-tick CRC32 parity gate with `Game.ai_tier = 1` + DSi `< 1,700` tri budget across entire `3×3` / `32×32` map.
* **`Unit X` (`make test`):** 3,000-tick deterministic ghost CRC match (upgrading to cross-platform PC ↔ DSi CRC check + real-run `≤ 5 KB` ghost size check).
* **`Supers Rise` (`tests/*.cpp`):** Linux ASan/UBSan arena fuzzing, bot mission walkthroughs, closed-gate flight clamping, all-hero relay destruction, hub/save checks, Ruin adaptation tests, off-screen CPU/Vulkan renders + upcoming **real human playtest pass**.

---

## 5. Complete Inventory of Artifacts & Prototypes Produced Across Both Chats
1. **Blueprints & Design Specs:** `protocol_zero_blueprint.md`, `voxel_engine_blueprint.md`, `alma_city_blueprint.md`, `superior_builder_spec.md` (Rev 2 audited), `OSTIE_WORKS_MASTER_GUIDE.md`, and all 6 standardized GDDs (`Civil-Cities-X_GDD.md`, `Civil-Auto-X_GDD.md`, `Unit-X_GDD.md`, `Spar-X_GDD.md`, `Voxel-X_GDD.md`, `Supers-Rise_GDD.md`).
2. **Starter Headers & Visual Prototypes:** `fx32.h`, `hal.h`, `gfx.h`, and interactive dual-screen DSi SVG viewer `owa_volt85_dsi_viewer.html`.
3. **Complete Verified Archive (`Ostie-Works-Studio-X-Complete.zip`):** Contains `OSTIE_WORKS_MASTER_GUIDE.md`, `Studio-X/` (complete v0.1 runtime, 96-car DB, *PEAK* procedural meshes, 5 playable cartridges, `studio_x_main.cpp`, `ow_packer.c`, `ow_verify.c`, `Makefile.dsi`, `CMakeLists.txt`, `build_win.bat`, `build_verify.sh`, `home-server/server.py`), `GDDs/`, and `Existing-Prototypes/` (`Civil-Cities-X` `v3-playable` + `spec-rewrite`, `Unit-X` `ironfall`, `Voxel-X` `OstieCraft` v0.2 + M4.1/M4.2 + `wip/save-v2`, `Supers-Rise` `ProtocolZero_Complete` through Stage 15).
