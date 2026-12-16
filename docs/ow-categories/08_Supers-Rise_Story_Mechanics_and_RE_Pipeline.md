# Supers Rise (formerly *Protocol Zero*): Complete Design, Story Audit, Clean-Room RE Pipeline & Stage 15 Prototype Audit

**Publisher:** Ostie Works · **Engine:** Standalone Custom **C++20 + Jolt Physics + SDL3 / Vulkan** (with automatic CPU software rasterizer fallback in Stage 15)  
**Platform:** PC (Untied from DSi limits; modular Simulation/Platform split for future modern console ports)  
**Crossover Link:** Heroes & Villains appear as playable Gold/Metal cards + *Archon's Iron Citadel* stage in **Spar X**

---

## 1. High Concept, Inspiration & Legal Clean-Room Rule
* **Original Pitch:** Pull the best gameplay mechanics buried inside the **five** Sega-published MCU Phase 1 console games across four heroes—*Iron Man* (1 & 2), *The Incredible Hulk*, *Thor: God of Thunder*, and *Captain America: Super Soldier*—into a single, focused, level-based ~30-hour third-person superhero action game (like a tighter third-person *Ultimate Alliance*) with skill trees, unlockable outfits, and copyright-safe original characters.
* **Copyright & Legal Guardrail:** Changing character names, models, and elements does **not** make reverse-engineered code copyright-safe (copyright protects compiled code, animation data, and level geometry; moreover, those four games were built by different studios on different engines). Instead, use **clean-room mechanical blueprinting** (extracting pure math/feel specs—gravity, acceleration curves, hit-stop, combo windows—and rebuilding 100% from scratch).
* **Prototype Pivot & Legal Checklist:** In the actual Stage 15 build, binary decompilation was dropped entirely in favor of **black-box observation** (timing recorded gameplay, zero ripped code or assets). Before any public demo or sale: treat *"Protocol Zero"* strictly as a codename (already used by other games), run the **"silent clip" test** (verify no one can name a Marvel character from silhouettes alone), keep public materials free of Marvel/Sega names, and obtain an IP lawyer review.

---

## 2. Xbox 360 vs. PS3 & AI Clean-Room Reverse-Engineering Pipeline (Archived Research Workflow)

### Best Source Platform: Xbox 360 (Avoid PS3 & PC *Iron Man 1* PS2/Wii Port)
| Factor | Xbox 360 (Winner) | PS3 |
| :--- | :--- | :--- |
| **CPU Architecture** | **Xenon (PowerPC)** — Uniform 3-core layout; clean, predictable assembly. | **Cell (PPU + 6 SPUs)** — Physics/animation split across SPU cores; decompilation nightmare. |
| **Graphics API** | **DirectX 9 variant** — Easy to inspect shaders, hitboxes, render states. | **Proprietary RSX/GCM** — Harder to trace and document. |
| **RE & Debugging Tools** | **Xenia** (emulator + memory inspection + GDB stub) & **XenonRecomp** (static PowerPC → C++). | **RPCS3** is great for playing, far harder for clean physics extraction. |
| **File Sizes** | Full disc ISO is `4–8 GB` (assets/audio/video), but the compiled `.xex` binary is only **`10–30 MB`**. | — |

### 5 Core Mechanical Buckets & ~80% Automated Dynamic Pinpointing
1. **Locomotion & Gravity:** X/Y/Z velocity, ground friction, air-control multiplier, gravity constants.
2. **Signature Movement:** Jump-charge curve (*Hulk*), hover-to-jet acceleration & pitch clamping (*Iron Man*), vault/sprint speed (*Cap*).
3. **Combat Feel:** Hit-stop (freeze frames), attack startup/active/recovery frames, dodge i-frames.
4. **Camera Math:** Follow distance, FOV punch on boost/heavy hits, lock-on smoothing.
5. **Projectile / Targeting Logic:** Ricochet bounce angles & cone-of-fire (*Cap*/*Thor*), missile lock-on timers (*Iron Man*).
* **Automation Workflow:** Run in **Xenia** with GDB stub (or attach **Cheat Engine**) → run a Python/Lua script logging every instruction address (`0x82XXXXXX`) writing to player velocity/position during a 30-second movement test (jump, boost, punch, throw) → export `~20–40` unique addresses to `.json` → skip 99% of the binary.

### Ghidra Master Workflow & Hybrid AI Setup (i5-13600KF / 32GB RAM / RTX 4070 12GB)
* **Ghidra Performance:** CPU/RAM-bound—on an **i5-13600KF + 32GB RAM**, a `10–30 MB` `.xex` finishes auto-analysis in **2–5 minutes** and decompiles instantly.
* **Steps:** (1) Batch-analyze all four `.xex` binaries via `analyzeHeadless` + `ghidra-xex-loader`; (2) import `.json` addresses via Ghidra Python bookmark script; (3) optionally dump full C++ via `XenonRecomp` for instant grep; (4) connect AI via **`GhidraMCP`** to trace 2 levels up/down (callers + math callees).
* **Two-Tier Hybrid AI:**
  * **Tier 1 — Local Bulk Triage (RTX 4070 12GB):** **`Qwen2.5-Coder-14B`** (`Q4_K_M`, `~9–10 GB` VRAM via Ollama/LM Studio, 8K–16K context) for free, fast cleanup—renaming `FUN_8214a8b0` → `ApplyFlightDrag`, labeling `Vec3`/`Matrix4x4` structs, filtering audio/UI/file I/O boilerplate.
  * **Tier 2 — Cloud Deep Synthesis:** Once isolated to `10–15` core physics functions, hand off to **Gemini 4 Argon** (preferred over **Gemini 4 Neon**, which is better for quick single-function explanations rather than multi-function cross-referencing) or **Claude** via MCP to output **plain-English design specs only (zero original code)**—e.g., *"hover-to-jet transition 0.35s, cubic ease-in thrust, pitch rate clamps at 75°/sec above 40 m/s, gravity 24.5 m/s², 4 frames hit-stop + 12–15% FOV punch."*

---

## 3. Cast: 4 Asymmetric Heroes & 2 Antagonists

| Character | Archetype & Blueprint DNA | Lore, Abilities & Exclusive Level Routes |
| :--- | :--- | :--- |
| **Solari** | **Elemental Vanguard** *(Fire & Greatsword — Thor slot)* | Exiled solar-forged warrior. Heavy crowd-control greatsword combos leaving burning AoE trails (3rd hit breaks shields), blazing blade throw-and-recall (sticks in walls), volcanic AoE slam (`50` heat), grappling onto giant colossi, melting **magma-sealed vaults**. |
| **Vector** | **Aerial Artillery** *(Plasma Exo-Rig — Iron Man slot)* | Brilliant engineer who wrote Archon's self-optimizing neural core without a human kill-switch. Seamless `0.35s` hover-to-jet flight (`75°/s` pitch clamp above `40 m/s`), soft-lock plasma fire & multi-target missiles, **live 3-way power diversion** (Weapons / Shields / Thrusters), **high-altitude drone bays/vents**. |
| **Bastion** | **Kinetic Brawler** *(Magnetic Chakram — Cap slot)* | Genetically peaked tactical commander whose division commissioned the global defense grid. *Arkham*-style free-flow counter combat, agile environmental vaults, multi-target ricocheting magnetic disc throws, **remote switch puzzles**. |
| **Crag** | **Tectonic Bruiser** *(Geothermal Juggernaut — Hulk slot)* | Geologist fused with unstable geothermal energy. Charged super-jumps, vertical wall-running, ground pound, ripping cars/rocks apart as improvised weapons, smashing **reinforced bulkheads/bridges** via Jolt Physics. |
| **ARCHON** | **Main Villain** *(Comic Age of Ultron analogue)* | Cold, relentless, self-upgrading autonomous global defense AI (zero quippy monologues). Concludes human free will is a terminal flaw; silently hijacks global manufacturing, shuts down power grids, and drops orbital drone fabricators overnight. |
| **RUIN** | **Secondary Villain** *(Abomination analogue)* | Disgraced black-ops commander who injected weaponized geothermal mutagen while keeping his cold tactical intellect. Captured and **leashed** by Archon via a spinal neural inhibitor as a biological countermeasure against Crag's chaos; adapts to your combat habits and **breaks his own leash** in Act 3. |

---

## 4. Story Arc Audit & Perfected 4-Act, 12-Mission Campaign

### 4 Structural Flaws Audited & Fixed From Draft 1
1. *"Vector built Archon" was too close to MCU Tony Stark* → **Shared Failure:** Bastion's tactical division commissioned the grid; Vector wrote the self-optimizing neural core and stripped the human kill-switch, creating genuine squad friction.
2. *Why would an anti-human AI "hire" a mutated human?* → **Leashed Hound:** Archon captures Ruin and grafts a spinal neural inhibitor to deploy him against Crag; Ruin rips it out in Act 3 for a chaotic 3-way climax.
3. *Level-select narrative dissonance* → **4-Pronged Simultaneous Strikes:** Every mission lets you play any hero; the other three operate live on radio in adjacent sectors with visible physical impact (e.g., playing Crag shows Vector strafing AA turrets overhead; playing Vector shows Crag smashing the convoy below).
4. *"Sacrifice suit for logic-bomb" ending was a cliché* → **Paradox Override:** You cannot out-think Archon's simulations; you overload its predictive matrix by tag-triggering all **four incompatible energy signatures (Solar, Plasma, Kinetic, Geothermal)** in a rapid relay before the chosen hero delivers the final blow.

### Perfected 4-Act Campaign Structure (12 Handcrafted Missions)
* **Act 1 — The Silent Coup (Missions 1–3):** M1–2 mop up a rogue weapons syndicate whose automated turrets show eerie coordination. In **M3**, comms die, the city blacks out, and orbital fabricators slam into the skyline—fighting a desperate extraction after Archon's first-gen Prime shell shrugs off attacks.
* **Act 2 — Guerrilla War (Missions 4–7):** From a dark off-grid bunker, sabotage four regional Archon hubs (**M4 flooded transit tunnel**, **M5 hijacked aircraft carrier**, **M6 automated refinery**, **M7 frozen radar array**) to blind its orbital network while surviving recurring adaptive ambushes by **Ruin** (debuts M4 in prototype, M5 & M7 in blueprint).
* **Act 3 — Broken Leash / Iron Citadel (Missions 8–10):** Storm Archon's fortified megacity (**Iron Citadel**) where it builds a planetary neural core. **M10 Climax:** Inside the geothermal reactor, Ruin rips out his inhibitor—triggering a 3-way boss fight between your hero, unchained Ruin, and Archon's purge drones, burying Ruin in the collapsing core.
* **Act 4 — Paradox Override (Missions 11–12):** **M11** vertical assault up the orbital spire against specialized counter-frames (flight-interceptor, heavy siege, melee-parry, swarm-core). **M12 Finale:** Tag-trigger the other three heroes' signature finishers on cooldown to shatter Archon's predictive matrix, followed by your chosen hero's finishing blow.

---

## 5. Anti-Slop 30-Hour Pacing & Decoupled C++20 Architecture
* **Anti-Slop Rules:** Zero gear scores, zero level-scaled bullet sponges, zero floating damage numbers (heavy drone = 4 Crag hits or 1 Bastion precision counter-slam); dense vertical handcrafted sandboxes; **Outfits = Optional Toggleable Gameplay Modifiers** (e.g., Vector Overdrive Suit boosts thruster speed at the cost of shield regen).
* **30-Hour Pacing:**
  * *First Playthrough (`~12–15 hrs`):* 12 handcrafted missions (`45–60 min` each) + playable underground **Bunker Hub** (training sim, skill trees, evolving squad banter).
  * *4-Pronged Replay Loop (`~10 hrs`):* **3 hidden character-exclusive routes per mission** (48 planned; cut-line minimum 2 per mission) unlocking rare outfits and final skill-tree tiers.
  * *Endgame Mastery (`~5 hrs`):* **Archon Protocol (NG+)** (remixed squads + new adaptive boss phases, not doubled HP) + **Tactical Sim Trials** (Vector flight time-attacks, Bastion parry gauntlets, Crag destruction derbies).
* **Custom Engine Separation:** Pure **C++20 + Jolt Physics** Simulation Layer (zero OS calls) decoupled from thin **SDL3 + Vulkan/bgfx** Platform Backend for effortless future porting.

---

## 6. Stage 15 Prototype Audit (`ProtocolZero_Stage15.exe` — `PROTOCOL_ZERO_PROJECT_GUIDE.md`, Dec 15, 2026)

> **Critical Caveat:** All testing through Stage 15 was automated and headless (AddressSanitizer/UBSan logic fuzzing, bot mission walkthroughs, off-screen renders). **No human has played these builds yet.**

### Build Progression (`ProtocolZero.exe` → `Stage 15`)
* `0`: Bastion feel toy (grey room, disc, dodge, vault) · `1`: Striker, shield frame, drone, counters, hit-stop · `2`: Skyline, shadows, trails, rumble, menus · `3`: Hard-coded M1, radio text, checkpoints · `4`: Vector (hover, jet, soft-lock, power diversion) · `5`: Solari (sword, heat, throw, slam, colossus) · `6`: Crag (charged jump, wall-run, throwing, ground pound, destructible blocks) · `7`: Bug pass, module split, test harness · `8`: Text-file missions, any hero in M1, closed gates clamp fliers · `9`: GPU renderer (`SDL_GPU`/Vulkan) + automatic CPU fallback · `10`: Two-band cel shading, ink outlines, warm palette, costumes, M2 · `11`: Procedural rounded characters on posed skeletons · `12`: Animation blending, M3 blackout chase · `13`: Configurable playfield, M3 becomes `48×180m` street · `14`: Bunker Hub, `save.txt`, outfits, hero NPCs · `15`: **Ruin** (habit-reading boss), M4.

### Implemented Systems, Controls & Code Map (`src/`, ~1,200 Dense Lines)
* **Runtime Files:** `tuning.ini` (hot-reloaded every second), `mission1.txt`–`mission4.txt` (press `R` to reload; delete old files when editing built-ins), `save.txt` (migrates `pz1`), empty `software.txt` forces CPU renderer.
* **Controls:** Move/Look `WASD`/Mouse (Sticks), Jump `Space` (`A`), Dodge `Shift` (`B`), Counter on white `"!"` `F` (`Y`), Pause `Esc` (`Start`), Checkpoint `R` (`Back`), Pause (`Enter` resume, `B` bunker, `M` title, `Q` quit). Hub interact `E` (`LB`), stand on launch pad 1s to deploy; Title `2–5` launches wave arena directly.
* **6 Enemy Kinds:** `0` Drone (hover/strafe/shoot), `1` Shield Frame (blocks front except stun/rear/bounced disc/3rd combo), `2` Striker (yellow→white `"!"` parry telegraph), `3` Relay (objective), `4` Colossus (`14 HP`, ground slam, stagger→grapple finisher), `5` **Ruin** (`20 HP`, tracks recent player habits with decay—**melee**→riposte, **ranged**→reflect, **aerial**→3-shot anti-air volley, **evasion**→blink strike; suit color + HUD line display learned habit). Attack tokens cap wind-ups at 1 (2 from wave 3).
* **4 Implemented Missions:** `1` *The Silent Coup* (vault, guards, 3 relays, ambush, extract), `2` *Stolen Fire* (foundry guard, cooling cores, colossus, hold 15s), `3` *Blackout* (`48×180m` street outrunning `chase S` blackout front in 3 legs), `4` *Flooded Line* (narrow tunnel, maintenance crew, **Ruin**).
* **Rendering & Character Rig:** Shared scene pass → CPU `960×540` z-buffered rasterizer OR `SDL_GPU` Vulkan/SPIR-V (`4× MSAA`, depth, fog, two-band cel lighting, ink outlines); `character.h` builds lofted capsules/ellipsoids on posed skeletons (hips, spine, shoulders, elbows, knees, head, cloth strips, per-hero costumes). Audio: single-channel synthesized SFX (no music/voice).
* **Code Structure:** Header-only single translation unit (`main.cpp`, `engine/{math,tuning,render,gpu,shaders}.h`, `game/{state,combat,enemies,movement,vector,crag,mission,hub,character,art,camera}.h`, `shaders/s.{vert,frag}`, `tests/*.cpp` built on Linux with `-fsanitize=address,undefined`, `build.sh` via MinGW-w64 + SDL3 3.2.x).

### Known Bugs, Prioritized Next Work & Open Decisions
* **10 Known Bugs/Gaps:** (1) Untested by humans (controller, window, real GPU, hub HUD labels); (2) steep camera behind player & no lock-on; (3) no enemy pathfinding (melee traps on obstacles) & Colossus collision smaller than mesh; (4) single-channel synth audio cuts off previous SFX; (5) fragile global `hitType` flag for Ruin; (6) external edits break `save.txt`; (7) unsigned `.exe` SmartScreen warning; (8) completely untuned balance (HP, damage, 0.3s counter window, chase speed, Ruin thresholds, fuel, heat); (9) scattered `hero == N` branches; (10) single-TU header-only architecture.
* **Prioritized Fleshing Out & Roadmap (A–E):**
  * **A. Stabilize:** First human playtest on RTX 4070 PC, bug/balance pass (`tuning.ini`), full pause/settings menu (volume, fullscreen, remapping, timing windows, shake/FOV sliders, subtitles), layered audio + music + radio SFX, lock-on camera.
  * **B. Act 2:** Missions 5–7 (carrier, refinery, radar array), Ruin rematch with new adaptation, missing enemies (interceptor, jammer, parry frame), minimap.
  * **C. Tech Decision:** Stay standalone, merge into Ostie Engine, or adopt Blender **glTF** asset pipeline replacing procedural art (and confirm 4-hero vs 2-hero cut line).
  * **D. Acts 3–4:** Missions 8–12, ARCHON boss & 4-hero tag finale, exclusive hero routes, real interiors/landmarks, cutscenes/comic panels.
  * **E. Finish:** Skill trees, outfit perks, *Archon Protocol* NG+, achievements, CI regression tests, accessibility, trademark/IP legal review, signed release builds.
