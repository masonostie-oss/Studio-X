# Civil Cities X (formerly *Superior* / *Superior MI*): Complete Design, Alma Map, Expansions & Prototype Audit

**Publisher:** Ostie Works · **Engine:** `Studio-X` / `ow-core` (C99) · **Lineage:** 3D/DSi+ evolution of the *Monster* line  
**Platforms:** PC (`1080p–4K`, `60–120+ FPS`) & Nintendo DSi (`256×192` dual-screen, `30 FPS` open-world floor) + Future Consoles  
**Saves:** `city.owc` (~100–300 KB; 3,600B starter spec layout) + `garage.owg` (bidirectional with *Civil Auto X*) + `shared_home.bin` (Home Server)

---

## 1. High Concept & Design Pillars
**Civil Cities X** is a stylized open-world crime, small-town life, and creature-collecting sandbox modeled directly on **Alma, Michigan**. It blends *GTA V*-style free-roam sandboxes, grounded *PEAK*-style stamina rooftop climbing, 32-byte collectible creatures, cozy side-hustles, sight-first *Strangers & Freaks*, and Lazlow-style talk radio into a unified C99 engine running identically on a 2009 Nintendo DSi and a modern 4K PC.

1. **Small-Town Authenticity Over Generic Islands:** Real Midwestern crossroads geography—brick downtown, college campus, big-box retail strip, winding river, mountain-bike/rail trails, and regional airport—packed with unscripted roadside encounters.
2. **One *PEAK* Visual Language:** Flat/vertex-shaded low-poly silhouettes (`~45–80` tris per vehicle, `≤ 2,048` tris/frame on DSi) with global **BGR555** palettes for razor-sharp readability at `256×192` and clean modern styling on PC.
3. **True Cross-Save & Co-Op Continuity:** Single customizable 64-byte protagonist, shared 96-car `garage.owg`, 20 Hz PC-host ↔ DSi-client Wi-Fi/Tailscale co-op, and household `shared_home.bin` apartment/garage/cash pool.

---

## 2. Protagonist, Customization & Traversal

### Single Deeply Customizable Protagonist (`64B PlayerAppearance`)
* **Why One Protagonist (No Character Switching):** Saves DSi RAM, avoids remote-character streaming, and makes drop-in LAN/Tailscale co-op seamless (friends drop in with their own 64-byte character).
* **Cyberpunk 2077-Style Start + *Fortnite*-Style Original Cosmetics:**
  * Modular low-poly paper-doll sub-meshes: base body frame (male/female), hairstyle, facial hair/makeup, headwear/hats, glasses/accessories, tops/jackets, pants, shoes, and quirky back-bling (mini arcade cabinet, skateboard, starter creature plushie).
  * Original mix-and-match wardrobe: streetwear hoodies, flannel shirts, racing jackets, tactical vests, goofy original animal onesies (raccoon, deer, frog). *(Copyrighted costumes explicitly dropped.)*
  * **Hardware Palette Swapping:** Skin tone, eye color, hair color, and clothing colors are 4-bit/8-bit palette indices swapped in VRAM—thousands of combinations at zero extra memory. On PC, the same 64 bytes map to higher-res textures/smoother meshes with zero conversion.
  * **Emote Wheel:** Dances, waves, sit-downs, and goofy co-op emotes usable anywhere (including mid-vignette).
  * **In-World Persistence & Shops:** Visit downtown clothing stores, barbershops, your safehouse mirror, win rare accessories from the **Macro Center Claw Machine**, or unlock themed gear via street races and *Strangers & Freaks*.

### Traversal & Camera (Grounded Decision)
* **Finalized Grounded Traversal (Zero Sci-Fi):**
  * **PEAK-Style Stamina Climbing & Parkour:** Hold `Y` against brick walls, chain-link fences, water towers, grain silos, college bell towers, and rooftops to climb/mantle (`fx32` stamina bar); vault over car hoods and dumpsters during foot chases. Rain makes brick and metal slippery, giving **Coffee Shop espresso buffs** (extra grip + stamina regen) real gameplay value.
  * **Real-World Parachute (Late-Game):** Regular base-jumping parachute bought at the Regional Airfield once piloting is unlocked.
  * **3 Camera Modes (`Select` / `Tab`):** 3rd-Person Chase Cam, 1st-Person Eye/Hood Cam, and Classic Chinatown Overhead Cam.
* **Archived Cut Concept (*BotW* "O-Glove" Gadgets — Deliberately Dropped):**
  * Earlier drafts explored bootleg Macro Center/OWA prototypes: **Mag-Grip** (*Ultrahand/Magnesis*), **Freeze-Zap** (*Stasis*), **Phase-Hop** (*Ascend*), and **Rewind-Chip** (*Recall*, scoped to 16–24 dynamic props with a 60-frame position ring buffer ≈ 15 KB RAM), plus a collapsible paraglider.
  * **Why Cut:** Deemed too sci-fi for a grounded Midwestern town; cutting them tightened tone and removed heavy physics overhead on the DSi ARM9.

---

## 3. World Design: Alma, MI Base Map (`00_alma_base.pak` — `32×32` Blocks = `2 km × 2 km`)

Modeled on real Alma, MI geography: **Superior Street** (East–West), **Wright Avenue / Business US-127** (North–South), **Pine River** (diagonal SW–NE), **M-46**, **Cheesman Rd / Meijer** (Macro Center corridor), **Alma College**, **Riverside Park / Pine River Park / Highland Park / Luneack Landing**, **Alma Mountain Bike Trail**, **Fred Meijer Heartland Trail**, and **Gratiot Community Airport (KAMN)**. Surrounded by Midwestern boundaries (farmland, woods, river, highway interchanges) with **4 natural compass expansion sockets**.

### The 6 Base-Map Districts
| District | Grid Coords | Key Landmarks & Gameplay Functions |
| :--- | :--- | :--- |
| **Center: Wright × Superior Hub** | `bx 14–18, bz 14–18` | Starter slice; brick storefronts, **Marge's Coffee Shop** (stamina buffs + Barista Rush + job board), **Fast-Food Drive-Thru** (wedged-customer vignette), alleys for *PEAK* climbing. |
| **Northeast: M-46 Strip & Macro Center** | `bx 19–27, bz 6–13` | Wide 4-lane commercial boulevard, enterable **Macro Center** superstore (Claw Machine + PDA apps/creature scanners), gas stations, late-night parking-lot drift meets & Street Races. |
| **Northwest: College Hill & Upper Dam** | `bx 4–13, bz 4–12` | Brick campus quads, dorms, pedestrian shortcuts where cop cars struggle, multi-tier parkour roofs, Upper Pine River dam spillway (rare water-type 32B creatures in rain). |
| **West: Superior West & Safehouse** | `bx 2–13, bz 14–20` | Starter Apartment + 2-car garage (`garage.owg`), grocery store, Midwestern residential streets, **West Socket** to **Regional Airfield** (stunt jumps, smuggling, hangar safehouse, base-jumping parachute, bush plane, future fast-travel hub). |
| **Southwest: Riverside Park & Trails** | `bx 3–14, bz 21–29` | Wooded *PEAK* pine trails, Heartland Trail, dirt mountain-bike trails (off-road rare spawns & covert deliveries), footbridges, Pine River boat dock (smuggling runs), *Duck Conspiracy* vignette. |
| **Southeast: Rail Yard & Auto Shop** | `bx 19–29, bz 20–29` | Freight rail tracks, industrial warehouses (Rico & Sterling Vance's crew), buyable **Back-Alley Auto Shop** (10-car walkable showroom, working lift, Customer Car Service, Exotic Exports chalkboard). |

### Exact `3×3` Starter Neighborhood (Vertical Slice B — `192m × 192m`, Fits in DSi RAM All at Once)
| `(15, 15)` **Campus Edge** | `(16, 15)` **Wright Ave Strip** | `(17, 15)` **Macro Center Mini** |
| :--- | :--- | :--- |
| College quad, brick dorms, pedestrian walkways, hidden alley shortcut to lose police heat. | **Fast-Food Drive-Thru** (bottom-screen touch menu) + **Gas Station & Mart** (refuel, snacks, register holdup). | Enterable tech/hardware store (PDA apps, creature scanners) + parking-lot **Street Race** marker. |
| **`(15, 16)` Superior St West** | **`(16, 16)` Main Crossroads** | **`(17, 16)` Brick Downtown** |
| **Starter Apartment & 2-Car Garage** (bed save + creature PC box) next to **Grocery Store** (treats & cooking). | 4-way **Wright × Superior** intersection with working traffic lights, crosswalks, and **Delivery Job** pickup. | Walk-in **Coffee Shop** (buffs + local job board), buyable storefronts for passive income, alley **Fight Club**. |
| **`(15, 17)` Trailhead & Woods** | **`(16, 17)` River Bridge** | **`(17, 17)` Riverside Park** |
| Start of paved rail-trail & dirt bike path—wild **32-byte creatures** spawn along the treeline. | Low-poly bridge over Pine River with **Construction Barricade** blocking south/east roads until full 32×32 map is built. | Riverbank park, gazebo, water-edge creature spawns, quiet hangout spot with co-op partner. |

### Streaming, Altitude LOD & Pocket Interiors
* **Ground Bubble (DSi):** `3×3` full-detail near blocks + `5×5` ultra-low-poly outer proxy ring (`~20` tris/block) masked by DS GX sky-haze fog (`95m–165m`).
* **Piloting Over a 2 km × 2 km Town (DSi Fix):** Above `30m` altitude, DSi automatically switches from Near Detail to `5×5` / `7×7` ultra-low-poly Proxy LOD meshes (`~20` tris/block) + GX sky fog, keeping the whole town skyline under `~1,400` tris at locked 30 FPS (PC renders full detail + shadows).
* **Pocket-Interior Template System (`Y = -100`):** Reusable enterable interior templates tucked at `Y = -100` for Safehouse + 2-car garage, Macro Center, Coffee Shop, Gas Station & Mart, Grocery Store, Back-Alley Auto Shop, and working Fast-Food Drive-Thru.

---

## 4. Three Layered `.pak` Map Expansions (`ow_pak_mount`)
Mounting an expansion `.pak` over `00_alma_base.pak` automatically overrides the border barricade block at its compass socket without changing a single coordinate in the base map:

1. **Add-On 1 — St. Louis, MI (`01_st_louis.pak` · East Socket · `24×24` Blocks = `1.5 km × 1.5 km`):**
   * Connected seamlessly east across the **US-127 / M-46 overpass**, Washington Ave / M-46, and the Pine River.
   * **Landmarks:** *"Middle of the Mitten"* monument & red-brick Downtown Mill St (street-race checkpoint/photo spot); **Pine River Hydro Dam & Mill Pond** (navigable directly by boat from Alma's Riverside Park); **The Fenced Cleanup Zone** (overgrown old chemical plant superfund site—lore explanation for glowing variant 32B creatures + Sterling Vance shady land-grab subplot); **St. Louis Salvage & Sleeper Garage** (junkyard Barn Find wrecks towable back to your Alma Auto Shop).
2. **Add-On 2 — Ithaca, MI (`02_ithaca.pak` · South Socket · `24×24` Blocks + 8-Block US-127 Corridor):**
   * Connected south via a compressed 8-block **US-127 / State Rd rural highway strip** (passing lanes, farm stands, highway patrol speed trap).
   * **Landmarks:** **Gratiot County Courthouse Square** (stone clocktower—tallest southern *PEAK* climb + Saturday farmers' market); **Grain Elevators & Rail Depot** (climbable metal silos for parachute base-jumping + freight-train heists); **County Fairgrounds & Dirt Oval** (playable figure-8 / dirt-oval stock-car track for Huron & Cavalier beaters); **Wind-Turbine Farmland** (top-speed testing, tractor roadblocks, barn-find rumors).
3. **Add-On 3 — Mount Pleasant, MI (`03_mt_pleasant_[nw|ne|sw|se].pak` · North Socket · `64×64` Blocks = 4× Alma):**
   * `4 km × 4 km` (`4,096` blocks) split into **four `32×32` quadrant `.pak` layers** (`sw`, `se`, `nw`, `ne`) via a compressed **US-127 North Expressway** to keep DSi load times fast and stay within `OW_PAK_MAX_ENTRIES = 2048`:
     * **SW:** CMU-inspired **University Campus & 30,000-Seat Stadium** (brick halls, dorm quads, climbable stadium parkour, late-night diners, campus street races).
     * **Central Spine:** **Mission Street** 4-lane commercial corridor (car dealerships expanding the 96-car showroom, fast-food drive-thrus, strip malls, heavy traffic).
     * **SE:** Soaring Eagle-inspired **East Resort & Arena District** (Sterling Vance's crown jewel—luxury resort tower, concert amphitheater, high-stakes underground poker/street-racing syndicate serving as optional **Act 4 / Endgame Expansion**).
     * **NW:** **Chippewa River & Island Park** (river rapids, covered bridges, skatepark bowls for bikes & *PEAK* parkour, rare woodland creatures).
     * **NE:** **Northern Pine Woodlands & Rally Trails** (dense *PEAK* pine forests and dirt logging roads for Timberline 4×4s and Tanuki rally builds).

---

## 5. Story, Cast, Radio, Strangers & Freaks, Soft AI & Side Loops

### 3-Act Free-Form Campaign & Real-Time Cinematics (`< 4 KB`)
* **Premise:** Your custom protagonist teams up with **Devon** (`D` — Macro Center tech), **Rico** (`R` — small-town hustler), and **Marge** (`M` — downtown diner/coffee legend) to stop slick out-of-town developer **Sterling Vance** from buying out and bulldozing Alma's historic core.
* **Free-Form Flow:** Colored map initials (`D`, `R`, `M`) and optional PDA texts—ignore story missions for 30 hours to decorate, grind coffee shifts, or catch creatures. Zero hard loading screens; failing pops instant **Retry Checkpoint** or **Exit to Free-Roam**.
* **In-Engine Cutscenes (`< 4 KB` each in `story.pak`):** Scripted camera keyframes + NPC animation/emote cues + dialogue text/voice blips. Zero video files; your exact 64B protagonist appears live at both `256×192` DSi and `1440p` PC. Cutscenes pause ambient AI and hand NPCs seamlessly back to Tier 1/Tier 2 brains.

### Lazlow-Style Talk Radio (*Central 104.7 — The Mid-State Meltdown*)
* **Host & Format:** An exhausted, overly dramatic local radio host trying to run a serious community call-in show while Alma loses its mind—unhinged callers arguing about potholes, weird Pine River creatures, Sterling Vance resort conspiracies, and aggressive **Macro Center** & **OWA** ads.
* **Reactive Broadcasts:** Host comments live on air after major story heists or street races (*"Someone just drove a stolen Timberline through the strip mall—callers, what is happening to our downtown?"*).
* **DSi Audio Tech:** Streams off SD card as **IMA-ADPCM** decoded by the **ARM7** (`~16 KB/sec`; a full 30-minute talk show is `< 30 MB` on SD and uses virtually zero ARM9 CPU or main RAM).

### Sight-First *Strangers & Freaks* Vignettes
No cluttered icon spam—you physically spot bizarre events while cruising, triggering a pulsing `?` or blue dot on your bottom-screen PDA within `~80m`:
* **The Drive-Thru Window Guy:** A crooked **Huron** sedan in the drive-thru lane with a guy's legs kicking out the pickup window arguing over missing fries; cashier barks (*"Sir, you can't just climb in here!"*). **Help Him** → $150, goofy fast-food visor cosmetic, follow-up side mission; **Chaos Option** → steal his running car or emote next to him; **PC Soft-AI Bonus** → `ROBBED` flag in 16B `NpcMemory` makes him yell at you next time you enter the diner.
* **The Shopping-Cart Drag Racer:** Guy in Macro Center parking lot strapping a leaf blower to a shopping cart—test it down Superior St or race him in an OWA K-Haul kei-truck.
* **The River Duck Conspiracy:** Paranoid Riverside Park local convinced ducks are surveillance drones—leads straight to a hidden rare creature spawn along the bike trail.
* **The Nighttime Rain Driver:** Stranded gas-station NPC refusing to drive in nighttime rain—give a ride for cash and a secret garage tip.

### Scalable Soft AI, 32-Byte Creatures & Cozy/Mobile Loops
* **Scalable Soft AI (`16B NpcMemory`):** Saves `PUNCHED`, `SAW_WEAPON`, `ROBBED`, `HELPED` flags + disposition (`-128..+127`). Runs lightweight contextual barks on **DSi (Tier 1 FSM)** and upgrades automatically to persistent grudges, utility scoring, and daily schedules on **PC (Tier 2)**.
* **32-Byte Creatures (`Monster 85` Compatible):** Wild spawns along riverbanks, parks, dam spillways, and bike trails; catching/battling; active partner creature follows you or rides shotgun; safehouse PC box synced across PC/DSi and Home Server.
* **Cozy & Side Loops:** **Barista Rush** (Marge's Coffee Shop), **Macro Center Claw Machine**, **Phone Arcade** (block-dropper, endless runner), apartment decorating, street races, deliveries, gas-station holdups, alley fight clubs, boating, piloting, buyable storefronts, and **Back-Alley Auto Shop** (10-car showroom, Customer Car Service, Exotic Exports).

### Visual Prototype Artifact (`owa_volt85_dsi_viewer.html`)
* Handcrafted inline SVG viewer of the protagonist's **OWA Volt-85** (mismatched primer-gray front fender, boxy cabin, octagonal 4-spoke wheels) in *PEAK* flat-shaded style inside a dual-screen Nintendo DSi viewport (Superior Street backdrop with GX sky-haze fog + bottom-screen PDA GPS minimap & 104.7 FM bar), with live BGR555 palette switching, `crispEdges` toggle, HUD toggle, and standalone `.svg` export.

---

## 6. Locked 4-Phase Build Order & Existing Prototype Audit (`HANDOFF.md` + `ROADMAP.md`)

### Strict 4-Phase Build Sequence
1. **Phase 1 — Open World & Character:** `3×3` Wright × Superior neighborhood + *PEAK* visuals + 64B Character Creator + 3-mode camera + grounded *PEAK* climbing. *Exit Gate:* Walk Alma as custom character at 30+ FPS DSi / 60+ FPS PC.
2. **Phase 2 — Cars & Enterable Interiors:** Driving physics, traffic splines, 6 starter car brands, pocket interiors (`Y = -100`: Safehouse + garage, Macro Center, Coffee Shop, Gas Station, Grocery, Drive-Thru), Home Server Shared Pool. *Exit Gate:* Drive out of garage, hit drive-thru, enter Macro Center, save `city.owc`, swap SD card PC ↔ DSi.
3. **Phase 3 — Creature Collecting, Cozy Loops & Cross-Play:** 32B creatures, cozy/mobile minigames, Scalable Soft AI, 20 Hz PC ↔ DSi cross-play.
4. **Phase 4 — Full World, Boating/Piloting & Story:** Full `32×32` Alma map, boating & Airfield piloting, 3-Act `< 4 KB` cinematics, buyable businesses, Easter eggs, and layered `.pak` add-ons.

### Existing Prototype Technical Audit (Repo: `masonostie-oss/superior-game`)
* **CI Workflow (`.github/workflows/build.yml`):** Three jobs—`windows` (MinGW cross-compile `superior.exe`), `dsi` (`skylyrac/blocksds:slim-latest` Docker → `superior.nds`), and `release` (`build-N`). *Pitfall:* Unzip step overwrites source folders if old `superior-v*.zip` stays in repo.
* **`v3-playable/` (Runs Today):** Single shared `core/game.c` (compiles clean `-std=c99 -Wall -Wextra` on host gcc; Windows/DSi untested locally) + Win32/OpenGL 1.1 `pc/main.c` + libnds `dsi/main.c` (renders every 3rd VBlank ≈ 20 FPS; 96-byte `superior.sav`). Includes 3D Alma map, 3-mode camera, 6 cars, climbing/mantle, paper-doll character, pedestrians, 4 creatures, race, delivery, drive-thru guy, save/load. Missing SDL3/GL3.3, `fx32`/arena/world modules, `city.owc`, interiors, character creator, Tier 1/2 AI, cross-play, audio/radio.
* **`spec-rewrite/` (About Half Written, Compiles Individually, Does Not Link Yet):**
  * *Written:* `core/fx32.h/.c` + `fx32_lut.inc` (`tools/gen_tables.py`), `core/arena.h/.c` (1.5 MB safe NDS default until TWL 16 MB flag confirmed), `core/input.h`, `core/world.h/.c` (3×3 blocks, 32 AABBs each, SOLID/CLIMBABLE/WATER/TRIGGER, asphalt 0 / sidewalk 0.2 / bridge 0.5), `data/map_3x3.c` (10 triggers), `core/vehicle.h/.c`, `core/player.h/.c`, `core/npc.h/.c` (12 pedestrians, runtime `ai_tier`), `core/creature.h/.c`, headers (`mission.h`, `interior.h`, `save.h`, `game.h`), `gfx/gfx.h`, `gfx/gfx_common.c` (`GFX_TRI_CAP 1700` DSi), `gfx/font5x8.inc`, `hal/hal.h`.
  * *Not Yet Written:* `game.c`, `mission.c`, `interior.c`, `save.c`, `net.c`, `models_greybox.c`, `gfx_gl.c`, `gfx_ds.c`, `hal_sdl3.c`, `hal_dsi.c`, `CMakeLists.txt`, `Makefile.dsi`, `tests/`.
* **Spec Discrepancies & Bugs Caught During Audit:**
  * `city.owc` spec says 3,584 bytes, but offsets `[1552..3599]` sum to **3,600 bytes** (used 3,600 in `save.h`).
  * Safehouse/Garage/Cafe triggers at `Z = 96` sat in the middle of the 12m road—moved to building faces: Safehouse `(22,87)`, Garage `(34,87)`, Cafe `(148,88)`.
  * Determinism test must force `Game.ai_tier = 1` so PC and DSi CRCs match.
  * `creature_tick` has a duplicate flee update (`* 3 / 100 * 1` line) to delete; `npc_tick` has an empty `else if (... == 0 || ... == 3) { }` branch to remove; `vehicle.c` had `TPS_` replaced with `20` by `sed` (switch to `TPS` constant); wild creature spawns need collision checks; pedestrians ignore collision; police heat has no cruiser/chase yet; wheels are boxes instead of 8-sided cylinders; `font5x8.inc` readability unverified.
  * *Not Yet Started:* Audio/Central 104.7 radio, UDP/Home Server sync, Barista Rush, Phone Arcade, Alley Fight Club, police chases, rain/day-night visuals, traffic cars/lights, creature battles, emotes beyond selection.
