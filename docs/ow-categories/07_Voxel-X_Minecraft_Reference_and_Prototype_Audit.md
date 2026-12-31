> **Part of the original design pack, kept as history (noted 2026-12-31).** For Voxel X as it is now, go by the Voxel-X repo: its [README](https://github.com/masonostie-oss/Voxel-X), [change log](https://github.com/masonostie-oss/Voxel-X/blob/main/CHANGELOG.md) and [project guide](https://github.com/masonostie-oss/Voxel-X/blob/main/docs/Voxel-X_Project_Guide.md). The game has replaced this file's block list, height, multiplayer and world settings plans.

# Voxel X (formerly *OstieCraft* / *Voxel PCDS*): Minecraft Reference, Architecture & Prototype Audit

**Publisher:** Ostie Works · **Engine:** `Studio-X` / `ow-core` (C99) / Standalone `Voxel PCDS` prototype  
**Platforms:** PC (`1080p–4K`, `60–120+ FPS`) & Nintendo DSi (`256×192` dual-screen, `30 FPS`; also boots in DS mode with shorter view) + Future Consoles  
**Saves:** Unified `.oww` world folder (`world.meta`/`level.oww` + `r.X.Z.oww`/`.orr` + `save.journal`) — zero conversion between PC and DSi

---

## 1. Complete Reference: Official & Fan-Made Versions of *Minecraft* (Chat 2 Origin)

### Official Core Editions (Active)
| Edition | Platforms | Notes |
| :--- | :--- | :--- |
| **Java Edition** | Windows, macOS, Linux | Original 2009 version; full community modding, snapshots, custom servers. |
| **Bedrock Edition** | Windows, Android, iOS, Xbox One/Series X\|S, PS4/PS5, Switch/Switch 2, ChromeOS, Fire OS | Native C++ cross-platform codebase with Marketplace and unified multiplayer. |
| **Minecraft Education** | Windows, macOS, iOS, iPadOS, Android, ChromeOS | Built on Bedrock for classrooms (chemistry blocks, Code Builder, teacher controls). |
| **Minecraft: China Edition** | Windows, Android, iOS | Localized free-to-play Java and Bedrock editions operated by NetEase. |

### Official Discontinued & Legacy Editions
* **Legacy Console Editions (4J Studios):** Xbox 360, Xbox One, PS3, PS4, PS Vita, Wii U, original Nintendo Switch Edition.
* **Pocket Edition:** Original mobile C++ build (Android, iOS, Windows Phone, Fire OS) evolved into Bedrock in 2017.
* **New Nintendo 3DS Edition:** Specialized Pocket Edition port for "New" 3DS/2DS models with dual-screen inventory.
* **Pi Edition:** Free Creative-mode Raspberry Pi version with a Python coding API.
* **Apple TV Edition & Fire TV Edition:** Short-lived TV-box Bedrock/Pocket ports.
* **Gear VR & Windows 10 Mobile Editions:** Early VR and mobile ports discontinued with their platforms.
* **MinecraftEdu (2011–2016):** Third-party Java mod turned official classroom tool preceding *Minecraft Education*.

### Official Novelty, Browser & Experimental Releases
* **Minecraft Classic:** Original 2009 browser build, remade in 2019 at `classic.minecraft.net` for the 10th anniversary.
* **Minecraft 4k:** 4-kilobyte version Notch built for the Java4K contest.
* **PC Gamer Demo (2011):** Promotional Java demo (100 minutes per world).
* **April Fools' Joke Snapshots:** *Minecraft 2.0*, *3D Shareware v1.34*, *20w14∞* (infinite dimensions), *The Vote Update*, *The Poisonous Potato Update*.

### Official Spin-Off Games
* **Minecraft: Story Mode (2015) & Season Two (2017)** (Telltale Games; S1 also had a brief interactive Netflix version).
* **Minecraft Earth (2019–2021)** (AR mobile game with buildplates).
* **Minecraft Dungeons (2020) & Dungeons Arcade (2021)** (isometric hack-and-slash + collectible-card arcade cabinet).
* **Minecraft Legends (2023)** (action-strategy Piglin defense).
* **Minecraft Dungeons II (2026)** & **Minecraft Blast (TBA)**.

### Notable Fan-Made Versions (4 Categories)
1. **Open-Source Rewrites & Standalone Clones:** **Luanti (formerly Minetest)** (C++/Lua engine with subgames **VoxeLibre** [formerly *MineClone 2*] and **Mineclonia**), **ClassiCube** (C rewrite of Classic on PC, Web, DS, 3DS, PSP, Vita, Switch, PS1, N64, Dreamcast), **TrueCraft** (C# clean-room Beta 1.7.3), **Craft** (fogleman minimalist C/OpenGL).
2. **Retro Console & Handheld Demakes (Homebrew):** **DScraft** (Smealum's DS 3D homebrew + newer **DSi-Craft** forks), **Lamecraft / Minecraft PSP**, **CavEX & WiiCraft** (Wii Beta 1.7.3 ports), ultra-retro demakes/demos for **PS1, N64, Game Boy/GBA, NES, SNES, Atari 2600, TI-84**.
3. **Browser & Web Ports:** **Eaglercraft** (Java 1.5.2 / 1.8.8 compiled to JS/WASM), **Paper Minecraft** (Griffpatch 2D Scratch demake), **Bloxd.io** (browser voxel minigames).
4. **Alternate-Timeline Forks & Total Conversions:** **Better Than Adventure! (BTA)** (Beta 1.7.3 alternate timeline with seasons/biomes/blocks), **ReIndev** (Indev/Infdev fork), total conversion modpacks (**RLCraft**, **GregTech: New Horizons**, **Vault Hunters**).

---

## 2. "Java Brain, Bedrock Body" Architecture & How to Beat *Minecraft*
* **Target Baseline:** Match **Java Beta 1.7.3** (or Java 1.0) mechanics first (deterministic 20 TPS tick loop, exact redstone/piston timing, clean block/item IDs, open local worlds) with **DSi (16 MB)** as the hardware floor—then grow toward the best of modern Java and Bedrock without "Lite" edition splits.
* **7 Ways Voxel X Beats Vanilla *Minecraft*:**
  1. **Zero Friction, Under-2-Second Boot:** Native C99, 100% offline, zero launchers, zero Microsoft account checks, zero Marketplace/telemetry/Realms paywalls.
  2. **True "One World, Any Hardware" Ownership:** Pull an SD card out of a DSi, drop the world folder on a 4K PC (or 3DS/Switch/O-series), and keep playing with zero conversion.
  3. **Native `16×16×16` Cubic Chunks:** Real verticality (massive caverns, sky islands, towering mountains) without tall-column RAM blowups.
  4. **Tight Curated Gameplay (No Bloat):** Curated **256-block v1.0 roster** keeps every block, tool, and mechanic meaningful with zero Java-vs-Bedrock parity bugs.
  5. **Effortless Peer-to-Peer Co-Op:** Direct UDP LAN / Tailscale hosting with zero central auth servers.
  6. **Native Dual-Screen Ergonomics:** Top screen 100% HUD-free 3D viewport; bottom touch screen holds instant 9-slot hotbar, 2×2 & 3×3 crafting grids, chest/furnace management, and optional *Metroid Prime Hunters*-style touch look.
  7. **Built-In Era & Rule Toggles:** World-creation switches (Beta terrain vs. deep caves, classic vs. modern combat, hunger on/off) baked cleanly into C99 modules.

---

## 3. Open-Source Reference Stack & Conflict Resolution Audit
* **Reference Combo:** **ClassiCube** (BSD-3, multi-platform `Platform.h`/`Graphics.h` HAL) + **DScraft / DSi-Craft** (DS 3D GX limits, display lists, culling) + **CavEX** (C99 Wii/PC Beta 1.7.3 — **GPLv3, strictly read-only architectural study** to keep Ostie Works MIT-licensed) + **Craft** (MIT, delta-only saving) + **TrueCraft / Minestom / Glowstone** (MIT/Java clean-room rulebooks).
* **5 Technical Clashes Solved Up Front:**
  1. *ARM9 Has No Hardware FPU:* Replaced floats with **`20.12` fixed-point `fx32`** in `core/` for ARM9 speed and bit-exact PC ↔ DSi parity.
  2. *GX Display Lists vs. OpenGL VBOs:* `core/mesh.c` emits **hardware-neutral 8-byte packed vertices** (`x, y, z, u, v, light, normal, tex_id` or local `4.12 v16` + BGR555 flat tint); `gfx_gl.c` uploads to VBOs while `gfx_ds.c` compiles cached GX display lists.
  3. *16 MB DSi RAM vs. CavEX's 88 MB Wii:* Single static boot arena (`PROFILE_DSI` vs. `PROFILE_PC`), budgeting `~8 MB` on DSi for a **`5×5×4` (100 sections) or `5×5×5` active `16×16×16` bubble** (`4 KB` raw/section) with zero `malloc` fragmentation.
  4. *FAT32 SD Saves vs. Craft's SQLite:* Kept Craft's delta-only rule in flat Little-Endian **`.oww`** region files (`world.meta` 128B header + `r.0.0.oww` covering `8×8` chunks + append-only `save.journal` with CRC32) using **RLE/LZ4** compression (`4 KB` → `400–800 B`, `< 1 ms` ARM9 decode).
  5. *License Hygiene:* MIT repo; never copy code from GPLv3 CavEX.
* **DSi Hardware Tricks:** Aggressive **greedy meshing** + hidden-face culling + frustum culling reduces a 4-chunk bubble to `600–1,000` quads inside the DS GX `2,048`-tri / `~1,536`-quad cap; ARM7 offloads audio via Maxmod.

---

## 4. Verification Gates & Blueprint Roadmap (M0–M4)
* **3 Core Verification Gates:**
  1. *Bit-Exact Determinism Gate:* `test_determinism.c` generates 16 sections + simulates 1,000 ticks of water/sand/redstone on PC and DSi with an identical CRC32 hash.
  2. *DSi Memory & Frame Gate:* Full `5×5×4` bubble on real DSi/melonDS with zero runtime heap allocs, steady 30+ FPS, and ≥2 MB free RAM headroom.
  3. *SD-Card Round-Trip Gate:* Dig on PC → save `.oww` → play/place torches on DSi → save → reopen on PC with zero glitches or conversion.
* **Blueprint Milestones:** `M0` (Skeleton skybox + spinning `16³` chunk on PC & DSi) → `M1` (Deterministic terrain/caves + greedy mesher + CRC gate) → `M2` (Raycast dig/place + BFS sky/torch lighting + `.oww` SD round-trip) → `M3` (20 TPS AABB survival physics, inventory, crafting, furnace, chests, day/night) → `M4` (Redstone/pistons, fluids, Nether, mobs, next ladder ports).
* **Cross-Game Rewards:** Milestones unlock **Voxel Knight** Gold card & *Voxel Cavern* stage in **Spar X**, plus a voxel-block backpack cosmetic for `PlayerAppearance`.

---

## 5. Existing Prototype Audit (`OstieCraft` / `Voxel PCDS` — `OstieCraft_Project_Guide.md`, Dec 15, 2026)

### Current Status (v0.2 + M4.1 & M4.2 Green; M4.3 Uncompiled in `wip/`)
* **Repository Layout (`OstieCraft/`):** `README.md`, `LICENSE` (MIT), `THIRD_PARTY.md` (no Mojang code/assets), `Makefile` (`make test` | `make windows`), `Makefile.ds` (`BLOCKSDS`), `core/` (pure C99 integer-only with **float guard** rejecting `float`/`double`), `app/` (shared menus, HUD, game loop, bitmap font), `plat/win/main.c` (Win32 + OpenGL 1.1, no SDL), `plat/ds/` (libnds + icon), `tests/` (`test_core.c`, `test_app.c`), `tools/` (`gen_tables.py`, `gen_icon.py`), `binaries/` (`OstieCraft.exe`, `OstieCraft.nds`), `docs/` (`OstieCraft_Project_Guide.md`, `Portable_Voxel_Engine_Blueprint_v2.md`), `wip/save-v2/`. (External roadmap also tracked in Claude Doc *"Voxel engine build plan"*.)
* **Verified Passing (`make test`):**
  * Order-independent terrain gen, BFS lighting, greedy mesher, physics, Home Screen (`Play`: New World / My Worlds / Import Save; `Settings`), tested in core, PC layout, and DS two-screen layout.
  * **M4.1 Done:** 16-bit block states (`oak_log` axis variants, names, variants), parity hash unchanged.
  * **M4.2 Done (PC):** Deterministic `50 ms` `sim_step` + `.orp` replay recorder.
  * **Exact Verified Hashes & Power-Cut Output:** `power cuts: 355 kept the old state, 1 the new`, `sim digest: CBB33C77`, `self-check hash: F6CF6C72`.
  * **Studio-X Cartridge Verification:** `games/ostiecraft/ostiecraft.c` passes `ow-verify` at `341 / 2,048` tris and `12 KB` arena (`30 FPS` DSi).

### Known Gaps & Concrete Next Steps
1. **Never Run on Real Hardware:** Windows exe only ran under Wine on `0.1`; DS rom only ran in DeSmuME (DS mode) on `0.2`. Must test on real Windows PC and real Nintendo DSi (TWL mode via official BlocksDS).
2. **M4.3 (`wip/save-v2/`) Uncompiled:** Save v1 works and is power-cut tested, but is capped at `4,096` saved sections. `wip/save-v2/` (region files `r.<x>.<z>.orr` + `level.oww`) is written but has never been compiled.
3. **RAM Re-Measurement Needed:** The M4.1 16-bit block ID bump added `+4 KB` per `16³` section—must re-verify DSi RAM budget after compiling save-v2.
4. **M4.4 Gate:** Compile `wip/save-v2/`, pass the **100,000-section power-cut durability test**, and verify `sim digest: CBB33C77` matches identically on DSi.
5. **M5 Survival Core:** Stacked inventory UI, tool durability & mining speed, furnace/chests, day/night cycle, oriented stairs/slabs/doors → followed by biomes, flowing fluids, mobs, and redstone.
