# Ostie Works Ecosystem: Catalog, Naming Evolution, Charter & Repository Map

This document consolidates the overarching studio architecture, naming evolution, trademark/conflict checks, `Board.md` charter alignment, cross-save ecosystem, and GitHub repository topology discussed across both chats in the **New OW** notebook.

---

## 1. Two-Track Studio Strategy
The Ostie Works catalog is split into two distinct engineering tracks so handheld constraints never limit PC-first ambition, while all five cross-gen games share one C99 runtime, one visual language, and one cross-save ecosystem:

1. **The Studio-X Cross-Play & Cross-Gen Quintet (`[Title] X` — PC × DSi + Future Consoles):**
   * Powered by **`ow-core`** (strict C99 runtime, 20.12 fixed-point `fx32`, static memory arenas, Little-Endian serialization, DS 3D GX `4.12 v16` local scaling, *PEAK* flat-shaded BGR555 visuals, ARM7 IMA-ADPCM audio).
   * The **`X`** suffix designates the **Studio-X cross-play and cross-gen ecosystem** (mirroring how the **`85`** suffix designates Ostie Works' classic/retro hardware line like *Monster 85*, *Jumper 85*, *Ten 85*, *Studio 85*, *Royale 85*, and *Combat 85*).
2. **Standalone Untied PC Flagship (`Supers Rise`):**
   * Built in standalone **C++20 + SDL3 + Vulkan** (with Jolt Physics planned and automatic CPU software rasterizer fallback in the prototype).
   * Deliberately untied from DSi 16 MB RAM and 2,048-triangle limits to support rounded character skeletons, cel shading with ink outlines, structural destruction, high-speed flight, and a ~30-hour 4-Act superhero/villain campaign—while still lending its heroes and villains as playable Gold/Metal cards in **Spar X**.

---

## 2. Finalized Six-Title Lineup & Conflict Checks

| # | Finalized Title | Previous / Working Names | Engine & Target Platforms | Core Genre & Cross-Save Role | Real-World Conflict / Search Check |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | **Civil Cities X** | *Superior*, *Superior MI*, *Superior Street*, *Superior '85* | `Studio-X` / `ow-core` (C99) · **PC × DSi** (+ consoles) | Alma, MI open-world crime/life/creature sandbox (`city.owc` + `garage.owg` + `shared_home.bin`), grounded *PEAK* climbing, 32B creatures, *Central 104.7* radio. | Clean—no competing standalone games found. (Note: *Superior: Vengeance* exists on Steam as a roguelite.) |
| **2** | **Civil Auto X** | *Superior Auto*, *Horizon Racer*, *Superior: Redline*, *Superior Drift*, *Superior Club* | `Studio-X` / `ow-core` (C99) · **PC × DSi** (+ consoles) | Great Lakes Tri-City racing festival & GTA-depth Auto Shop; bidirectionally reads/writes `garage.owg` (all 96 cars) with **Civil Cities X**. | Clean—pairs directly with *Civil Cities X* to signal shared world and garage continuity. |
| **3** | **Voxel X** | *OstieCraft*, *Voxel PCDS*, *Blockwright*, *OstieWorld*, *Ostie's World* | `Studio-X` / `ow-core` (C99) · **PC × DSi** (+ consoles) | Portable Java-mechanics voxel sandbox (`16×16×16` cubic sections, greedy mesher, 256-block v1.0 roster, unified `.oww` saves). | No major voxel game conflict; note an unrelated crypto/GameFi token uses *Voxel X Network*. |
| **4** | **Unit X** | *IronFall*, *Dropframe*, *Ironwake*, *Shockfall*, *Unit 85* | `Studio-X` / `ow-core` (C99) · **PC × DSi** (+ consoles) | *Titanfall 2*-inspired parkour FPS + modular `UNIT-85` mech, 6-chapter campaign, Frontier Defense, and `5 KB` Gauntlet ghosts (`profile.owf`). | Clean—ties directly to `UNIT-85` and avoids colliding with 3DS/Switch's *IronFall: Invasion*. |
| **5** | **Spar X** | *Spar*, *Ostie Clash*, *Crucible*, *Throwdown* | `Studio-X` / `ow-core` (C99) · **PC × DSi** (+ consoles) | Classic MK 2.5D physical-button 2v2 tag fighter (zero touch) + *Injustice* Mobile card/gear progression (`spar.ows`); imports `city.owc` avatar & crossover cast. | Clean in PC/console gaming (only unrelated matches: a senior memory-card site and a mobile party app). |
| **6** | **Supers Rise** | *Protocol Zero* (codename) | Standalone **C++20 + Jolt Physics + SDL3/Vulkan** · **PC** (Untied) | ~30-hour 4-Act asymmetric superhero/villain action campaign (Solari, Vector, Bastion, Crag vs. ARCHON & RUIN); lends cast as cards in **Spar X**. | Clean—only close match is a *Minecraft* modpack (*Rise of the Supers*). Note: *"Protocol Zero"* is already used by other games, so keep it strictly as an internal codename. |

---

## 3. Complete Naming Brainstorm History (Archived for Reference)
Before locking in the `[Title] X` + `Supers Rise` convention, several naming rounds were explored and rejected for being too derivative, sounding like mobile sub-brands, or clashing with existing titles:

* **Round 1 (Commercial Indie Rebrand — Rejected as too generic/fantasy):**
  * Voxel: *Blockwright* (alts: *Cornerstone*, *Gridlands*, *Hearthblock*)
  * Alma Open World: *Superior Street* (rejected for echoing *Sesame Street*; alts: *Superior, MI*, *Pine River*)
  * Racer: *Superior: Redline* (alts: *Motorstate*, *Great Lakes GT*, *Superior GT*)
  * Mech FPS: *Ironwake* (rejected *Dropframe* for sounding like lag and *IronFall* for colliding with *IronFall: Invasion*; alts: *Steeldrop*, *Outpost 85*)
  * Fighter: *Crucible* (alts: *Clashpoint*, *Spar*)
  * Superhero Action: *Protocol Zero* (alts: *Blackout Protocol*, *Aegis Zero*)
* **Round 2 (Three Naming Angles — Short/Punchy):**
  * *Brand-Anchored:* `OstieWorld`, `Superior`, `Superior Drift`, `Shockfall`, `Spar`, `Protocol Zero`
  * *Punchy & Minimalist:* `CubeWorks`, `Superior '85`, `Redline`, `Downrange`, `Throwdown`, `Protocol Zero`
  * *Gritty / Setting-Driven:* `Terra85`, `M-46`, `Blacktop`, `Orbital`, `Pitfight`, `Protocol Zero`
  * *(Checked and noted that generic single words like `Overworld` and `Hotdrop` are already active on Steam/Google Play.)*
* **Round 3 (Standalone Box-Art vs. Unified `85` Series):**
  * *Standalone:* `Ostie's World` / `Sandstone`, `Superior` / `Alma`, `Superior Club` / `Superior Drive`, `Heavy Drop` / `Relay`, `Spar`, `Protocol Zero` / `Archon`
  * *Unified `85` Series:* `World 85`, `Superior 85`, `Drive 85`, `Unit 85`, `Spar 85`, `Protocol Zero`
* **Final Decision (Round 4):** Keep `85` for the classic/retro line and adopt **`[Title] X`** for all five cross-play Studio-X games (`Civil Cities X`, `Civil Auto X`, `Voxel X`, `Unit X`, `Spar X`) alongside **`Supers Rise`** for the standalone PC superhero/villain flagship.

---

## 4. Alignment With Ostie Works Charter & `Board.md`
Every Studio-X project adheres strictly to existing Ostie Works canon and engineering rules:

* **Charter Principles:**
  * **100% Local-First & Offline-Capable:** Zero mandatory launchers, zero account sign-ins, zero Marketplace/microtransactions, zero energy timers, zero central auth servers or Realms paywalls.
  * **True User Ownership:** Open, portable local world and save folders (`city.owc`, `garage.owg`, `profile.owf`, `spar.ows`, `.oww`) that move freely between PC and DSi SD cards with zero conversion.
  * **Crash-Safe Save Canon:** Explicit checkpoint and pause-menu saving using append-only write-ahead journals (`save.journal`) + IEEE CRC32 verification to prevent FAT32 SD card corruption if a handheld battery dies.
  * **"Tool Before Companion" Tone Rule:** Reflected in *Unit X*'s `UNIT-85` mech (hyper-literal, dry deadpan tactical humor rather than overly quippy mascot writing).
* **Existing Ecosystem References:**
  * **`Board.md` "One at a Time" Queue:** Active queue noted during planning included the OQ 85 build order (`Ten 85 → Jumper 85 → Studio 85 → Royale 85 → Combat 85 → Monster 85`), `DSi Desktop 1.1` (MIT-licensed repo), and `PopPol Apex` / `PopPol Lab 2` (integer-math determinism benchmark matching PC word-for-word on DSi).
  * **Lineage Mapping:** `Unit X` is the 3D/DSi+ evolution of the **Combat** line; `Civil Cities X` is the 3D/DSi+ evolution of the **Monster** line (sharing 32-byte `Monster 85`-compatible creature genomes); `Voxel X` was initially slotted under `## Games` as a Parked/Next entry.
  * **OW-HAL & OW-GFX Rules:** `hal/` wires into `hal_display_info()`, `CANONICAL_2_1` / `FLUID_FILL` scaling, and `OWL_EVT_*` inputs. `OW-GFX 85` explicitly rules out 3D polygons on `OQ 85`, `OQ 90`, and `GBA`—setting the 3D hardware floor at **Nintendo DSi (16 MB) & up** (with DS Lite / OQ 95 in Tier 1 handheld low where applicable).

---

## 5. Connected SD-Card Cross-Save Ecosystem

| Title | Primary Save File(s) | Cross-Game Read / Write Interoperability |
| :--- | :--- | :--- |
| **Civil Cities X** | `city.owc` + `garage.owg` + `shared_home.bin` | Master owner of `64B PlayerAppearance` and `32B CreatureGenome`; reads & writes `garage.owg` (all 96 cars); syncs household pool/apartment/garage/creature box via Home Server. |
| **Civil Auto X** | `garage.owg` + `shared_home.bin` | **Bidirectionally reads & writes `garage.owg`**—every car bought, restored (Barn Finds), painted, engine-swapped, or tuned appears immediately in your Civil Cities X Alma safehouse garage. Shares 5 KB ghost leaderboards via Home Server. |
| **Unit X** | `profile.owf` (< 50 KB) + `gauntlet_ghost.owf` (~5 KB) + `maps/*.owm` | Stores pilot rank, campaign checkpoints, modular `UNIT-85` loadouts, cosmetics, and deterministic Gauntlet ghosts; triggers crossover Gold card/Gear unlocks in **Spar X**. |
| **Spar X** | `spar.ows` | **Automatically imports your custom 64B protagonist** directly from `city.owc`; sniffs `city.owc`, `garage.owg`, `profile.owf`, and `.oww` on disk/SD to unlock exclusive Gold crossover cards and Gear. |
| **Voxel X** | `.oww` world folder (`world.meta` / `level.oww`, `r.X.Z.oww` / `.orr`, `save.journal`) | Unified bit-exact PC ↔ DSi voxel world saves; milestones unlock **Voxel Knight** Gold card, *Voxel Cavern* stage in **Spar X**, and a voxel-block backpack cosmetic for `PlayerAppearance`. |
| **Supers Rise** | `save.txt`, `tuning.ini`, `mission1.txt`–`mission4.txt` (PC standalone) | Untied runtime; lends heroes (Solari, Vector, Bastion, Crag) and villains (ARCHON, RUIN) + *Archon's Iron Citadel* stage to **Spar X**. |

---

## 6. Seven-Repository GitHub Topology & Wiring
The ecosystem was split from an initial single monorepo layout (`Studio-X/` / `ostie-works/`) into **7 clean GitHub repositories**:

| Repository | Role | Wiring Strategy |
| :--- | :--- | :--- |
| **`Studio-X`** *(Starred)* | Core Engine & Editor (`ow-core` C99 runtime, `Studio-X.exe` Play-in-Editor, `vaults/` 96-car DB & *PEAK* procedural meshes, `ow-packer`, `ow-verify`, `Makefile.dsi`, `home-server/`). | Single upstream source of truth for all five `-X` repos; zero game-specific clutter inside the engine. |
| **`Civil-Cities-X`** | Alma, MI open world + layered `.pak` add-ons (St. Louis, Ithaca, 4× Mount Pleasant). | Links `Studio-X` via side-by-side workspace (`../Studio-X`) or git submodule (`deps/Studio-X`); produces standalone `.exe` + `.nds` and loads inside `Studio-X.exe`. |
| **`Civil-Auto-X`** | Tri-City Great Lakes racing festival & Auto Shop. | Links `Studio-X`; shares `vehicles.pak` and `garage.owg`. |
| **`Unit-X`** | Parkour & `UNIT-85` mech FPS. | Links `Studio-X`; builds `.exe` + `.nds` + `.owm` map packs. |
| **`Spar-X`** | 2.5D physical-button 2v2 MK tag fighter + card/gear meta. | Links `Studio-X`; builds `.exe` + `.nds`. |
| **`Voxel-X`** | Portable Java-mechanics voxel sandbox. | Links `Studio-X`; builds `.exe` + `.nds`. |
| **`Supers-Rise`** | Standalone PC superhero/villain action campaign. | Completely isolated CMake + C++20 + Jolt Physics + SDL3/Vulkan repo so heavy PC physics never collide with 16 MB DSi arena laws. |
