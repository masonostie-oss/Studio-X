# Unit X (formerly *IronFall*): Complete Design & Phase 1 Prototype Audit

**Publisher:** Ostie Works · **Engine:** `Studio-X` / `ow-core` (C99) · **Lineage:** 3D/DSi+ evolution of the *Combat* line  
**Platforms:** PC (`1080p–4K`, `60–120+ FPS`) & Nintendo DSi (`256×192` dual-screen, `30–60 FPS`) + Future Consoles  
**Files:** `profile.owf` (`< 50 KB`) + `gauntlet_ghost.owf` (`~5 KB`) + modular `maps/*.owm` (`50–300 KB`)

---

## 1. High Concept, Visual Identity & Audio
**Unit X** is a kinetic, *Titanfall 2*-inspired movement FPS and modular mech shooter powered by `ow-core`.

* **Visual Identity (*PEAK* × *Mirror's Edge* × *Titanfall*):** Skips muddy textures for high-contrast, flat/vertex-shaded low-poly geometry—cool concrete/slate industrial architecture, **bright safety-orange/yellow chevron panels** highlighting prime wall-run lanes, and glowing cyan/amber visors and mech weakpoints. Instantly readable at `256×192` on DSi and crisp stylized action at `1440p` on PC (with shadows, AA, and subtle bloom).
* **Audio Dopamine (ARM7 IMA-ADPCM):** Streams punchy mechanical SFX off SD via the DSi's ARM7 (Maxmod/ADPCM)—jetpack whooshes, heavy hydraulic mech stomps, and the crisp **kill-confirm *chirp***.

---

## 2. 6-Chapter Campaign & Story (Zero Filler)
* **Premise:** You are a frontier salvage/logistics pilot stranded on an orbital mining facility after a rogue mercenary syndicate hijacks the sector's relay tower. You inherit a battered, hyper-literal modular mech (**`UNIT-85`**) played with dry, deadpan tactical humor (aligned with Ostie Works' **"tool before companion"** rule).
* **6 Replayable Chapters (Scored for Speed & Style):**
  1. **The Gauntlet & Drop:** Tutorial parkour course + first combat drop onto the mining outpost.
  2. **The Relay Yard:** Open vertical industrial arena—first full Mech vs. Mech fight.
  3. **The Freight Line:** Wall-running and fighting across a moving high-speed maglev convoy.
  4. **The Foundry:** Tight indoor factory where you split up from `UNIT-85` (using **Auto-Mech Guard/Follow** to clear flanking routes).
  5. **Low-G Dock:** Reduced-gravity orbital shipyard—massive grapple swings and mid-air dogfights.
  6. **Orbital Core:** Combined-arms assault up the relay tower against the syndicate's boss Mech.
* **Real-Time Cinematics (`< 4 KB` each):** Scripted camera + animation timelines (same sequencer as *Civil Cities X*). Zero video files; your custom-painted Pilot and Mech appear live in every scene.

---

## 3. Pilot Locomotion (`fx32`), Tacticals & 8-Weapon Arsenal

### Deterministic `20.12` Fixed-Point Movement
* **Wall-Running & Double-Jump:** Left/right AABB raycasts detect chevron-flagged walls, clamp vertical gravity, tilt camera roll, refresh double-jump, and impart a forward speed boost (`1.25×` horizontal burst) on jump-off.
* **Slide-Hopping & Mantling:** Holding crouch on landing converts speed into a low-friction slide; jumping out preserves momentum. Includes a minimal **HUD speedometer** to reward chaining speed.

### 3 Pilot Tacticals
1. **Grapple Hook:** Fixed-point spring-physics tether for vertical launches, corner swings, and latching onto enemy mechs.
2. **Stim Surge:** Temporary burst to sprint speed, wall-run velocity, and instant health regeneration.
3. **Phase Shift:** Brief (~2-second) dimensional cloak/invulnerability to break locks, escape explosions, or flank behind mechs.

### Tight 8-Gun Arsenal (Zero Bloat)
| # | Standardized GDD Name | Earlier Working Name | Combat Role |
| :---: | :--- | :--- | :--- |
| **1** | **R-85 Carbine** | Carbine | Reliable full-auto mid-range standard issue. |
| **2** | **Volt-SMG** | SMG | High fire rate, pinpoint hip-fire while wall-running. |
| **3** | **Breacher Scattergun** | Pump Shotgun | Devastating close-quarters slide-hop shotgun. |
| **4** | **Valkyr Burst Rifle** | 3-Round Burst Rifle | Crisp, high-accuracy mid-to-long range 3-round burst. |
| **5** | **Longbow Rail-Sniper** | Rail Sniper | High-velocity precision rifle piercing weakpoints with scope zoom. |
| **6** | **Softball Drum-Launcher** | Plasma Launcher | Arcing sticky/splash grenades (also enables impulse-jumping). |
| **7** | **Smart-Lock Sidearm** | Smart-Lock Sidearm | Auto-acquires targets inside a generous HUD reticule—built specifically for DSi stylus play and casual co-op partners. |
| **8** | **Archer Anti-Mech Launcher** | Anti-Mech Charge Laser / Rocket | Lock-on anti-armor launcher stripping `UNIT-85` shields and hitting glowing critical spots. |

---

## 4. Modular `UNIT-85` Mech (`~200–220` Tris)
One articulated low-poly chassis replaces 7 separate mech models to save DSi VRAM, saved inside `< 50 KB` `profile.owf`:

| Modular Slot | Swappable Options | Gameplay Role |
| :--- | :--- | :--- |
| **Legs (Chassis Weight)** | **Strider** (Light, 3 dashes) · **Vanguard** (Med, 2 dashes, smoke) · **Bastion** (Heavy, 1 dash, high armor / frontal gun-shield) | Sets mobility vs. survivability. |
| **Primary Arm** | **Autocannon / Chain-Gun** · **Plasma Shotgun** · **Railgun / Plasma Railgun** · **Thermal Flamer / Thermite Launcher** | Main sustained firepower. |
| **Shoulder Ordnance** | **Lock-On Micro-Missiles / Tracking Salvo** · **Arc Stun Wave** · **Vortex Shield** (catches & reflects shots) · **Laser Shot** | Tactical utility and burst damage. |
| **Core Ability** | **Salvo Core** (missile barrage) · **Laser Core** (sustained beam) · **Blade Core** (high-speed melee) | Ultimate overdrive payoff. |

* **Rodeo & Batteries:** Pilots jump onto an enemy mech's back to yank its power cell for heavy damage, then plug that battery into their own mech or a co-op teammate's mech to restore shields.
* **Auto-Mech AI:** Disembark anytime to enter pilot-only vents/rooms while `UNIT-85` runs **Follow** or **Guard** mode.

---

## 5. Four "Forever" Modes, Unlockables & Co-Op Accessibility
All modes run 100% offline solo (with bots) or 2–4 player **Host-Authoritative LAN / Tailscale co-op** (PC hosts physics/AI; DSi joins via 20 Hz UDP):
1. **Frontier Defense:** Wave-based co-op/solo defense of a Harvester against grunts, drones, stalkers, snipers, and enemy mechs; spend scrap between waves on **Auto-Turrets**, **Arc Traps**, **Mech Batteries**, and chassis upgrades.
2. **The Gauntlet:** Speedrun parkour + target-shooting courses. Deterministic `fx32` runs save as **`~5 KB` input ghosts** (`4B`/frame) raceable across PC, DSi, and Home Server household leaderboards.
3. **Attrition / Bot Skirmish:** Team deathmatch with AI grunts, pilots, and mechs across modular `.owm` arenas.
4. **Salvage Raids:** Endless extraction ops—drop into a compact industrial sector, hack a terminal or defeat a boss mech, grab rare weapon/mech blueprints, and reach the evac dropship before reinforcements swarm.
* **Unlockables & Casual Co-Op:** Original *Fortnite*-style Pilot cosmetics (visors, armor trim, jump-kit trails, victory emotes) and Mech cosmetics (paints, glowing eye colors, nose-art decals) earned strictly via gameplay. Casual co-op partners can run a **Heavy Bastion Mech**, **Smart-Lock Sidearm**, **Auto-Turrets/Arc Traps**, or **Support Rodeo** battery drops without needing sweaty flick-aiming.

---

## 6. DSi Technical Budget, Controls & Phased Roadmap
| Resource / Spec | Exact Target / Design |
| :--- | :--- |
| **Geometry** | `≤ 1,600` tris/frame (`~900` BSP room + `2–3 × ~200` mechs + billboard/low-poly grunts & projectiles) at `30–60 FPS`. |
| **VRAM (656 KB)** | `1× 256×256` env atlas + `1× 128×128` weapon/mech atlas (16×16/32×32 paletted); bottom screen uses 2D sprite engine. |
| **RAM (16 MB)** | `3 MB` map/BSP + `3 MB` GX display lists + `3 MB` code/AI/audio + `7 MB` headroom; static arena allocation, zero `malloc` in matches. |
| **DS GX `v16` Fix** | Arena sectors capped at `64m` local coordinates scaled into `4.12 v16` (`>> 4`) before GX submission. |
| **DSi Controls** | `D-Pad` move, `L` shoot, `R` jump/wall-run/slide, `B` crouch/slide, `A` reload/embark, **Stylus on bottom screen** to aim (*Metroid Prime Hunters* style), plus edge touch-buttons (`Call Mech`, `Guard/Follow`, `Tactical`, `Weapon Swap`). |
| **Modular Files** | `maps/*.owm` (`50–300 KB`: BSP geometry, wall-run flags, navmesh, spawns) + `profile.owf` (`< 50 KB` with `save.journal` + CRC32). |

* **Phased Build Order:** **Phase 1** (64m Gauntlet slice + Carbine + 5 KB bit-exact ghost) → **Phase 2** (`UNIT-85` + Auto-Mech + 8 guns + 3 tacticals + 1 Attrition arena) → **Phase 3** (Frontier Defense + turrets/traps + `profile.owf` unlocks + PC-host ↔ DSi-client co-op) → **Phase 4** (6-chapter campaign + `< 4 KB` cinematics + boss mechs + Salvage Raids + `.owm` packs).

---

## 7. Existing Prototype Audit (`ironfall` — `STATUS_AND_PLAN.md`, Dec 15, 2026)

### What Is Built & Verified (Phase 1 Core)
* **Repo Layout:** `core/ow_fx.h` (20.12 `fx32`, integer sqrt, 16-bit angle `65536` full turn using top 10 bits), `core/ow_sintab.c` (1024-entry baked Python sin table, zero runtime floats), `core/ow_game.h/.c`, `tests/test_core.c`, `pc/pc_main.c` + `pc/Makefile` (SDL2), `nds/nds_main.c` + `nds/Makefile` (libnds), `docs/`.
* **Implemented Core Physics (Fixed `30 Hz` Tick, Foot Point, `1m = 4096 fx32`):**
  * Run speed `7 m/s`, stopping drag, slow-decaying overspeed drag, air control preserving speed, gravity `24 m/s²`, jump `8 m/s`, 1 double-jump (`7 m/s`, resets on landing & wall-run start).
  * **Slide:** Triggers crouched on ground at `≥ 6 m/s`, low drag, ends below `~2.5 m/s` or release; jumping out keeps velocity (slide-hop).
  * **Wall-Run:** Auto-latches airborne moving forward `≥ 3 m/s` touching chevron-flagged wall; gravity `~15%`, capped fall speed, accelerates toward `9 m/s` along wall, camera roll tilt, max `60` ticks (`2s`), wall-kick on jump, no instant re-latch.
  * **Carbine:** `7.5` shots/s hitscan, sphere targets occluded by AABB slab test.
  * **Gauntlet Room:** Floor, ceiling, 4 walls (west/east chevron lanes), low block, chevron pillar, ledge, 5 targets; finishes when all 5 targets are down and writes `best.owg`.
  * **Verified Tests (`make test`):** 3,000-tick RLE ghost (`8 bytes/run`) replays with identical `ow_state_crc` every tick; wall-run, slide, airborne, carbine hit, floor collision, and scripted wall-run scenario pass.

### All 10 Known Problems & Unverified Gaps (Fix Before Phase 2)
1. **Frontends Never Compiled/Run:** Neither SDL2 (`pc_main.c`) nor devkitARM (`nds_main.c`) were installed in sandbox—expect compile errors in `nds_main.c` (`v16` typedef ordering, libnds GL calls, `ndstool` flags).
2. **Cross-Platform Determinism Untested:** Must run the same ghost on PC and DSi/melonDS/DeSmuME and compare final CRCs (verify `int64` mul/shift, negative signed right-shift, division truncation).
3. **Ghost Size Target Unproven:** Random dense 3,000-tick test was `24 KB` vs `~5 KB` target; need real-run measurement, yaw delta/quantization, plus header/map ID/version/CRC.
4. **Wall-Run 33-Tick Drop Bug:** Scripted wall-run ended at tick 33 with player dropped to `y = 0.8` (uninvestigated); convoluted `sp` speed expression in `ow_step` needs clean rewrite.
5. **Untuned Feel:** Speeds, gravity, slide thresholds, and wall-run feel are pure guesswork—zero human playtesting yet.
6. **Collision/Movement Gaps:** No ceiling check on un-crouch, no mantling/ledge grab, no step-up, axis-separated AABB only (no slopes or BSP).
7. **Whole-Wall Lanes:** Wall-run requires holding forward and flags entire walls rather than panels.
8. **DS Renderer Incomplete:** Untextured flat boxes, no culling, no lighting, no bottom-screen HUD, uses float `glTranslatef` instead of fixed-point `glTranslate3f32`; touch-look sensitivity is a guess.
9. **PC Renderer Debug-Only:** Wireframe debug view + basic HUD.
10. **No Damage/Enemy Model Yet:** Targets are spheres with no weakpoints/headshots, no health, no enemies.
* **Engine Rebase Note:** The prototype was written fresh without `ow-core` (uses 65536 angles, `/8` scale, no `OWL_EVT_*`, no `.owm` loader, no `profile.owf` journal)—needs rebasing onto `ow-core` (`4096` angles, `>> 4` `v16` scale, `profile.owf`).
