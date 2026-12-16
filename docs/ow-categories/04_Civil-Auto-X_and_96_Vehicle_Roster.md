# Civil Auto X (formerly *Superior Auto*) & Complete 96-Vehicle Roster

**Publisher:** Ostie Works · **Engine:** `Studio-X` / `ow-core` (C99)  
**Platforms:** PC (`1080p–4K`, `60–120+ FPS`) & Nintendo DSi (`256×192` dual-screen, `30–60 FPS`) + Future Consoles  
**Shared Saves:** Bidirectional **`garage.owg`** (syncs seamlessly with *Civil Cities X*) + `shared_home.bin` (Home Server ghost leaderboards & shared garage)

---

## 1. High Concept & Bidirectional Ecosystem Sync
**Civil Auto X** is a *Forza Horizon 5*-inspired Great Lakes open-road racing festival paired with a *GTA Online*-depth Auto Shop. Wider road splines and lower building density than downtown Alma allow the Nintendo DSi to push **30–60 FPS** comfortably inside the 2,048-triangle GX cap.

* **Seamless `garage.owg` Sync:** Both **Civil Cities X** and **Civil Auto X** mount the exact same `garage.owg` file (`64B` `ow_vehicle_record_t` per car). Buy a beat-up **OWA K-Haul** kei-truck or **Tanuki** hatchback in *Civil Cities X*, boot *Civil Auto X*, drop in a Huron V8 swap, add drift tires and a custom BGR555 paint job, save—and that exact tuned sleeper is waiting in your Alma safehouse garage on both PC and DSi.
* **Home Server Bonus:** Your household `shared_home.bin` garage lets you and your girlfriend test-drive each other's tuned builds across the festival map and race each other's 5 KB deterministic ghosts.

---

## 2. World Map: The Great Lakes Tri-City Festival (`00_tricity_festival.pak`)
Originally envisioned as a generic Great Lakes 4×4 km festival (Festival Hub, Silver-style Sand Dunes, Northern Pine rally, Great Suspension Bridge & coastal cliffs, Countryside Barn Finds), the finalized map unifies **Alma, St. Louis, and Ithaca** into one seamless **`64×64` block (`4 km × 4 km`)** open-road loop with zero loading screens:

| Quadrant | Location & Theme | Signature Roads, Arenas & Stunts |
| :--- | :--- | :--- |
| **Southwest** | **Alma (Festival Hub & Airfield)** | Horizon-style Main Festival Stage sitting where Alma's Regional Airfield meets town, **Full Auto Shop & Dyno Bay**, Test-Track Skidpad, **1-Mile Airfield Drag Strip**, and **Downtown Alma Brick Street Circuit** (90° corners past Macro Center, Superior St, and Pine River bridges). |
| **Northeast** | **St. Louis (US-127 Overpass & Drift Docks)** | **US-127 / M-46 Cloverleaf Interchange**, Mill Pond Bridge, and the **Mid-Michigan Gymkhana & Drift Park** (converted St. Louis industrial cleanup yard packed with shipping-container hairpins, tandem drift zones, and warehouse ramps). |
| **Southeast** | **Ithaca (US-127 Straight & Dirt Oval)** | Long 4-lane **US-127 South Straightaway** engineered for **200+ mph S1/S2 Speed Traps**, Wind-Turbine country gravel sweepers, Courthouse corner, and the **Gratiot Dirt Oval** rallycross arena. |
| **Northwest** | **Pine River Woods & Great Lakes Sand Dunes** | Backroads connecting Alma and St. Louis, steep **Sand Dunes (Danger Sign stunt jumps)**, river-crossing splash zones, and Northern Pine dirt/mud forestry rally stages. |

### Core Gameplay Loops, 4 Seasons & Signature Events
* **PR Stunts:** Live **Speed Traps**, **Drift Zones**, **Speed Zones**, and **Danger Signs** with 1–3 Star mastery targets.
* **4 Dynamic Seasons (Toggleable or Rotating):**
  * **Summer:** Peak dry tarmac grip.
  * **Fall:** Wet leaves and slick braking zones.
  * **Winter:** Snow and ice physics—tailor-made for **Timberline** snowplow trucks and **Valkyr** AWD winter coupes.
  * **Spring:** Heavy rain and muddy river trails.
* **6 Tri-City Barn Finds:** Rumors ping your bottom-screen GPS; track hidden rusted classics in barns/warehouses across Alma, St. Louis, and Ithaca (e.g., **Bellini Cuneo** 80s wedge supercar, **Cavalier Pony-66** fastback) and restore them straight into `garage.owg`.
* **Signature Events:** Street Sprints, Circuit Races, Dirt Rally Stages, Tandem Drift Zones, Airfield Drag Meets, and **The Tri-City Goliath** (~7-minute perimeter endurance race through Alma, M-46 bridge, St. Louis, US-127, Ithaca wind farms, and Pine River trails).
* **Deterministic `fx32` Ghosts & DSi Bottom Screen:** `5 KB` input ghosts (`4B`/frame) race identically across PC and DSi; DSi bottom screen displays live GPS radar, telemetry dyno curves, PI class badge, and *Central 104.7 FM* radio controls.

---

## 3. GTA Online-Depth Auto Shop (`64B VehicleRecord` in `garage.owg`)
Delivers ~90% of Los Santos Customs / *GTA Online* Auto Shop depth natively on both DSi and PC:

* **In *Civil Cities X* (Alma):** Buy the **Back-Alley Auto Shop** property—walkable 10-car showroom, working lift, **Customer Car Service** side-hustle (build NPC cars to spec and deliver scratch-free), and an **Exotic Exports** chalkboard.
* **In *Civil Auto X* (Festival):** Full tuning bay with live **`D / C / B / A / S1 / S2` Performance Index (`100–999`)**, instant **Test Track / Dyno** launch, drift/rally tuning presets, and exclusive **Engine Swaps**.
* **6 Modular Bolt-On Sockets (`~10–20` tris per part):** Front Bumper, Rear Bumper, Hood/Scoop, Spoiler/Wing, Exhaust, Roof/Roll-Cage (3–4 swappable parts each).
* **Paint, Finish, Stance & Underglow:** Primary, secondary, rim, and livery BGR555 palette swaps (enhanced with matte/metallic/pearlescent specular shaders on PC); `fx32` wheel matrix offsets for ride height & camber; 2-triangle projected neon underglow quad on asphalt.
* **Real `fx32` Performance Mods & Engine Swaps:** Engine (`Lv 0–5`), Turbo (triggers ARM7 IMA-ADPCM blow-off valve chirp), Transmission, Brakes, Suspension (`Street` / `Drift` / `Rally-Lift`), 5 Tire Compounds (`Street`, `Slick`, `Off-Road`, `Drift`, `Snow`), Armor, and **Engine Swaps** (`Huron V8`, `OWA Dual-EV`, `Tanuki Twin-Turbo`).

---

## 4. The Complete 96-Vehicle Roster (12 Companies × 8 Vehicles)

### Technical Footprint & Parametric Templates
* Each *PEAK* flat-shaded car is `~50–80` triangles (`~2.5 KB`), so all **96 vehicles** pack into **`~250 KB` total** inside `vehicles.pak` (DSi streams 8–12 active cars per neighborhood; `garage.owg` uses `uint8_t model_id` supporting up to 256).
* Derived rapidly in Studio-X from **6 parametric base chassis templates** (hatch, sedan, coupe/muscle, pickup, SUV, mid/rear-engine exotic) — 3 of which cover all 48 two-doors (3-Door Hatch [10], Front-Engine Coupe/Muscle [26], Mid/Rear-Engine Exotic [12]).
* *Code Audit Note:* While designed as a 48/48 split conceptually, the generated C table in `Studio-X/vaults/vehicles/vehicle_db.c` flagged `55` vs `41` in its door-count field (fixed in `ow_verify.c`).

### Master 8-Category Breakdown
| Group | Category | Count | Stock PI | Primary Role |
| :--- | :--- | :---: | :---: | :--- |
| **2-Doors** *(48)* | **1. Compacts & Hot Hatches (3-Door)** | 10 | D – B | Starter dailies, tight Alma alley shortcuts, rally/tarmac scrappers |
| **2-Doors** *(48)* | **2. Muscle, Classic Coupes & Cruisers** | 12 | D – A | Straight-line drags, stunt jumps, Barn Finds, burnout machines |
| **2-Doors** *(48)* | **3. Sports, Drift, Roadsters & GTs** | 14 | C – S1 | Macro Center drift loops, coastal cruisers, street-race staples |
| **2-Doors** *(48)* | **4. Supercars, Hypercars & Track** | 12 | A – S2 | Late-game heist targets, US-127/Bridge top-speed runs, prestige builds |
| **4-Doors & More** *(48)* | **5. Sedans, Wagons & 5-Door Hatches** | 23 | D – A | Everyday Alma traffic, cop cruisers, sleepers, executive mob sedans |
| **4-Doors & More** *(48)* | **6. SUVs, Crossovers & Off-Roaders** | 10 | D – A | Pine River bike trails, Sand Dunes, winter snow stages |
| **4-Doors & More** *(48)* | **7. Pickups, Vans & Municipal Fleet** | 12 | D – B | Contraband hauls, snowplow ramming, armored cash vans, city services |
| **4-Doors & More** *(48)* | **8. Two-Wheelers (Moped & Bikes)** | 3 | D – S1 | Alleyway escapes, wooded trail shortcuts, high-risk speed runs |

---

### Complete 12-Company Index (All 96 Vehicles)
1. **OWA** *(Ostie Works Automotive — Michigan EV & Utilitarian):* `Volt-85` (boxy EV hatch), `Meridian` (compact sedan), `K-Haul` (electric kei-truck), `Apex-E` (AWD rally hot-hatch), `Courier-E` (compact delivery van), `Nomad-E` (retro boxy EV SUV), `Spark-GT` (lightweight EV roadster), `Proto-01` (experimental track EV hypercar).
2. **Huron** *(Detroit Big Three — American Iron & Police):* `Gratiot` (90s beat-up pickup), `Stang-79` (boxy classic muscle), `Interceptor` (V8 cop cruiser), `Wolverine GT` (widebody modern muscle), `Saginaw` (80s wood-panel station wagon), `Mackinac` (full-size family SUV), `Flint` (cheap 90s compact beater), `Lansing` (classic chrome-bumper sedan).
3. **Brimmer** *(German Luxury & Autobahn Performance):* `318x` (2000s drift-missile sedan), `M-Line Coupe` (balanced track coupe), `Autobahn` (fast touring wagon), `V12 GT` (heavy grand tourer), `Kassel` (compact luxury hatchback), `Bavaria-X` (sporty luxury crossover), `700-Lux` (executive mob sedan), `Renn-RS` (rear-engine flat-6 sports car).
4. **Tanuki** *(Japanese Street, Drift, Rally & Dailies):* `Kibo` (indestructible delivery hatch), `Kitsune` (pop-up headlight RWD drift coupe), `Fuji-WR` (AWD turbo rally sedan), `Shogun` (90s twin-turbo street legend), `Mochi` (tiny boxy kei-car), `Samurai-Z` (classic 70s fastback coupe), `Ronin` (rotary lightweight coupe), `Kyoto` (reliable mid-size commuter sedan).
5. **Timberline** *(Off-Road 4×4, Lifted Trucks & Heavy Rigs):* `Trailcat` (boxy 4×4 trail crawler), `Baja-6` (lifted desert/dune trophy truck), `Ironclad` (armored cash van), `Plowking` (dually pickup + snowplow ram), `Lumberjack` (classic 70s squarebody 4×4), `Outback-6x6` (six-wheel off-roader), `Dune-Bug` (open-cage sand rail), `Big-Rig` (heavy semi-truck cab).
6. **Bellini** *(Italian Exotics & Poster Supercars):* `Cuneo` (80s wedge Barn Find), `Strada` (mid-engine V8 exotic), `Tempesta` (scissor-door V12 flagship), `Corsa-X` (track-only aero hypercar), `Veloce-65` (vintage 60s grand tourer), `Piccolo` (tiny vintage Italian micro-car), `Gatto` (lightweight spyder convertible), `Furia` (widebody track-day special).
7. **Kestrel** *(British GTs, Track Toys & Classics):* `Sovereign` (spy-movie GT coupe), `Dart` (featherweight open-wheel track toy), `Pip` (classic tiny rally hatch), `Monarch` (ultra-luxury chauffeured saloon), `Spitfire` (mid-engine British supercar), `Highlander` (posh luxury off-roader), `Bramble` (vintage open-top roadster), `Apex-LM` (longtail Le Mans hypercar).
8. **Sora** *(Korean Tech, Value & Sleeper Performance):* `Pixel` (retro-futuristic pixel-light EV), `Pulse` (budget compact hatchback), `Sting-GT` (twin-turbo sleeper sportback), `N-Line` (pop-and-bang hot hatch), `Solstice` (modern family crossover), `Horizon` (sleek luxury executive sedan), `K-Drift` (budget RWD tuner coupe), `Nova-X` (cyber-styled electric coupe).
9. **Valkyr** *(Nordic Indestructible Bricks & Hypercars):* `Brick-240` (indestructible 80s boxy wagon), `Fjord` (turbocharged quirky liftback), `Tundra` (lifted all-weather cross-country wagon), `Nord-S` (sleeper turbo sedan), `Ragnarok` (record-breaking twin-turbo V8 hypercar), `Bifrost` (4-seat megacar), `Skadi` (winter rally coupe), `Odin-R` (carbon track monster).
10. **Cavalier** *(Classic American Muscle, Pony Cars & Land Yachts):* `Bandit` (70s T-top hood-bird muscle), `Vipera` (brutal V10 front-engine coupe), `Eldorado` (massive 60s tail-fin convertible), `Charger-69` (heavy stunt-jump muscle coupe), `El-Cam` (car-truck utility coupe), `Low-Rider` (working D-pad hydraulic cruiser), `Dragster` (stripped blower-hood street racer), `Pony-66` (classic fastback Barn Find).
11. **Pommier** *(French / Euro Quirky Compacts, Rally & Hyper-Luxury):* `Baguette` (wobbly vintage 2CV-style beater), `Clio-R` (mid-engine widebody hot hatch), `Tarmac` (Group-B rally legend), `Chateau` (hydraulic-suspension sleek sedan), `Riviere` (tiny coastal beach cruiser), `Lumiere` (W16 quad-turbo hyper-luxury coupe), `Coup-205` (nimble 80s pocket rocket), `Metro-V` (compact Euro city delivery van).
12. **Ironhorse** *(Municipal, Service, Fleet & Two-Wheelers):* `Alma-Transit` (local city bus), `Med-Unit` (ambulance), `Ladder-1` (fire truck), `Tow-Master` (flatbed/hook tow truck), `Post-Box` (boxy mail delivery truck), `Scoot-50` (goofy moped for downtown alleys), `Dirt-250` (off-road dirt bike for river trails), `Super-Bike` (high-speed street sportbike).

---

## 5. Deep-Dive Spec Tables: All 48 Two-Door Vehicles

### A. Compacts & Hot Hatches (10 Cars)
| Brand & Model | PI / Drive | *PEAK* Silhouette & Vibe | Role / Signature Auto Shop Mod |
| :--- | :--- | :--- | :--- |
| **OWA Volt-85** | **D** · FWD | Boxy 80s-futuristic EV hatch with mismatched primer fender | *Civil Cities X* starter car; sleeper AWD EV motor swap |
| **OWA Apex-E** | **B** · AWD | Wide-fender electric rally hot hatch with roof intake | Instant torque launch for dirt & city sprints |
| **Tanuki Kibo** | **D** · FWD | Indestructible 90s economy hatch; tall greenhouse | Classic delivery beater; giant bolt-on hillclimb wing |
| **Tanuki Mochi** | **D** · FWD | Tiny, ultra-narrow boxy Japanese kei-car | Fits down pedestrian alleys; hilarious V8 swap candidate |
| **Bellini Piccolo** | **D** · RWD | Stubby vintage Italian micro-car with rear engine louvers | Pure comedy cruiser; pops wheelies when maxed out |
| **Kestrel Pip** | **C** · FWD | Classic tiny British rally hatch with round headlamps | Rally-light pod bumper + checkered roof palette |
| **Sora Pulse** | **D** · FWD | Crisp budget commuter hatch with sharp angular trim | Cheap early-game tuner; clean street-stance kit |
| **Pommier Coup-205** | **C** · FWD | Nimble 80s French pocket rocket with red trim strip | Lightweight corner carver; tarmac rally mudflaps |
| **Pommier Clio-R** | **B** · RWD | Bulging mid-engine widebody hot hatch (no back seats) | Wild, twitchy street-race weapon |
| **Pommier Tarmac** | **A** · AWD | Boxy Group-B rally legend with massive rear vents | Dominates Northern Pine gravel stages |

### B. Muscle, Classic Coupes & Cruisers (12 Cars)
| Brand & Model | PI / Drive | *PEAK* Silhouette & Vibe | Role / Signature Auto Shop Mod |
| :--- | :--- | :--- | :--- |
| **Huron Stang-79** | **C** · RWD | Boxy late-70s Michigan muscle coupe with louvered rear glass | Affordable early muscle; twin-stripe hood & side pipes |
| **Huron Wolverine GT** | **A** · RWD | Modern widebody V8 brute with aggressive hood scoop | Alma's hometown street-race king; supercharger whine |
| **Cavalier Pony-66** | **C** · RWD | Clean 60s fastback silhouette with chrome bumpers | **Barn Find**; classic restomod build |
| **Cavalier Bandit** | **B** · RWD | Low 70s T-top muscle coupe with giant hood-bird livery | Built for outrunning Huron Interceptors on M-46 |
| **Cavalier Charger-69** | **B** · RWD | Long, flat-deck heavy muscle coupe | High mass smashes roadblocks and nails stunt jumps |
| **Cavalier El-Cam** | **C** · RWD | Mullet-energy car-truck utility coupe with open bed | Carries contraband crates in bed; drag slicks |
| **Cavalier Eldorado** | **D** · RWD | Massive 60s open-top land yacht with huge tail fins | Chill downtown sunset cruiser with whitewall tires |
| **Cavalier Low-Rider** | **D** · RWD | Boxy classic coupe with wire wheels | **Working hydraulics** (bounce/tilt via D-pad in idle) |
| **Cavalier Dragster** | **A** · RWD | Stripped-out street coupe with towering chrome blower | Ridiculous 0–60 acceleration; terrible turning radius |
| **Cavalier Vipera** | **S1** · RWD | Long-hood, cabin-back brutal V10 track coupe | Zero-mercy RWD speed; huge GT3 rear wing option |
| **Bellini Veloce-65** | **B** · RWD | Sweeping 60s Italian grand tourer with spoked rims | Ultra-rare classic exotic for high-roller car meets |
| **Kestrel Bramble** | **D** · RWD | Tiny vintage British open-top roadster | Sunday backroad cruiser; leather luggage rack mod |

### C. Sports, Drift, Roadsters & Grand Tourers (14 Cars)
| Brand & Model | PI / Drive | *PEAK* Silhouette & Vibe | Role / Signature Auto Shop Mod |
| :--- | :--- | :--- | :--- |
| **OWA Spark-GT** | **B** · RWD | Featherweight wedge EV roadster with glowing tail bar | Silent getaway car; instant mid-corner drift recovery |
| **Brimmer M-Line Coupe** | **A** · RWD | Clean, flared-fender German track coupe | All-around benchmark for circuit & street races |
| **Brimmer V12 GT** | **A** · RWD | Long, sleek heavy Autobahn grand tourer | High top-speed stability; VIP heist getaway car |
| **Brimmer Renn-RS** | **S1** · RWD | Sloped rear-engine flat-6 coupe with ducktail/GT wing | Razor-sharp braking and corner-exit traction |
| **Tanuki Kitsune** | **C** · RWD | Sleek 90s drift coupe with **animated pop-up headlights** | #1 Macro Center parking-lot drift build |
| **Tanuki Samurai-Z** | **C** · RWD | Iconic 70s long-nose fastback coupe with bolt-on flares | Classic street tuner; exposed front oil-cooler mod |
| **Tanuki Ronin** | **B** · RWD | Curvy, ultra-light rotary sports coupe | High-revving ARM7 rotary scream; flame exhaust pops |
| **Tanuki Shogun** | **A** · RWD | Wide, muscular 90s twin-turbo JDM street legend | Massive tuning ceiling—easily upgrades into **S2** |
| **Bellini Gatto** | **A** · RWD | Compact open-top Italian spyder | Nimble coastal/backroad carver |
| **Kestrel Sovereign** | **A** · RWD | Sculpted spy-movie British GT coupe | Classy penthouse flex; tuxedo/stealth matte palettes |
| **Sora K-Drift** | **C** · RWD | Affordable modern RWD tuner coupe | Best budget drift-zone starter |
| **Sora Nova-X** | **A** · AWD | Sharp, retro-cyber pixel-light electric coupe | Futuristic night-cruise look with neon underglow |
| **Valkyr Skadi** | **B** · AWD | Sturdy Nordic coupe with high clearance and roof lights | Built specifically for **Winter snow/ice** physics |
| **Pommier Riviere** | **D** · FWD | Quirky open-air French beach cruiser with canvas roof | Cozy co-op hangout car for Riverside Park & dunes |

### D. Supercars, Hypercars & Track Specials (12 Cars)
| Brand & Model | PI / Drive | *PEAK* Silhouette & Vibe | Role / Signature Auto Shop Mod |
| :--- | :--- | :--- | :--- |
| **OWA Proto-01** | **S2** · AWD | Brutalist, angular Michigan EV prototype with active aero fin | Hometown hypercar; unmatched 0–100 launch |
| **Bellini Cuneo** | **A** · RWD | Sharp 80s door-wedge supercar with giant box wing | **Barn Find** legend; iconic 80s neon palette |
| **Bellini Strada** | **S1** · RWD | Clean mid-engine V8 exotic with side air scoops | "First real supercar" milestone purchase |
| **Bellini Tempesta** | **S2** · AWD | Aggressive V12 flagship with **animated scissor doors** | Ultimate Alma status symbol; Exotic Export target |
| **Bellini Furia** | **S1** · RWD | Stripped widebody Italian track-day special | Brutal cornering grip; exposed carbon aero kit |
| **Bellini Corsa-X** | **S2** · RWD | Extreme low-slung endurance hypercar with roof snorkel | Pure speed-trap monster on US-127 / Great Bridge |
| **Kestrel Dart** | **S1** · RWD | Exposed-frame featherweight open-wheel track toy | Zero weight, insane agility on Alma streets |
| **Kestrel Spitfire** | **S1** · RWD | Sleek teardrop British mid-engine supercar | Smooth, forgiving S1 racer for twisty backroads |
| **Kestrel Apex-LM** | **S2** · RWD | Ultra-longtail Le Mans hypercar with central driver seat | Top-speed specialist; lowest drag in `fx32` physics |
| **Valkyr Ragnarok** | **S2** · RWD | Wide Nordic twin-turbo V8 megacar with dihedral doors | Highest raw top speed in the entire 96-car roster |
| **Valkyr Odin-R** | **S2** · RWD | Track-focused carbon aero beast with massive swan-neck wing | S2 circuit-lap record holder |
| **Pommier Lumiere** | **S2** · AWD | Sweeping horseshoe-grille W16 quad-turbo hyper-luxury coupe | Most expensive car in the game; effortless AWD rocket |

---

## 6. All 48 Four-Doors, SUVs, Pickups, Municipal Fleet & Two-Wheelers
* **Sedans, Wagons & 5-Door Hatches (23):** `OWA Meridian`, `Huron Flint`, `Huron Lansing`, `Huron Interceptor` (cop cruiser), `Huron Saginaw` (80s wood-panel wagon), `Brimmer 318x`, `Brimmer Kassel`, `Brimmer Autobahn` (touring wagon), `Brimmer 700-Lux` (mob sedan), `Tanuki Fuji-WR` (AWD turbo rally), `Tanuki Kyoto`, `Kestrel Monarch` (chauffeur saloon), `Sora Pixel` (EV), `Sora Sting-GT` (sleeper sportback), `Sora N-Line` (pop-and-bang hot hatch), `Sora Horizon` (executive sedan), `Valkyr Brick-240` (80s wagon), `Valkyr Fjord` (liftback), `Valkyr Nord-S` (sleeper turbo), `Valkyr Bifrost` (4-seat megacar), `Valkyr Tundra` (lifted cross-country wagon), `Pommier Baguette` (2CV beater), `Pommier Chateau` (hydraulic sedan).
* **SUVs, Crossovers & Off-Roaders (10):** `OWA Nomad-E` (boxy EV SUV), `Huron Mackinac`, `Brimmer Bavaria-X`, `Timberline Dune-Bug` (sand rail), `Timberline Trailcat` (4×4 crawler), `Timberline Outback-6x6`, `Timberline Baja-6` (trophy truck), `Timberline Lumberjack` (70s squarebody 4×4), `Kestrel Highlander` (luxury off-roader), `Sora Solstice` (family crossover).
* **Pickups, Vans & Municipal Fleet (12):** `OWA K-Haul` (electric kei-truck), `OWA Courier-E` (delivery van), `Huron Gratiot` (90s pickup), `Timberline Ironclad` (armored cash van), `Timberline Plowking` (dually + snowplow ram), `Timberline Big-Rig` (semi cab), `Pommier Metro-V` (Euro delivery van), `Ironhorse Alma-Transit` (city bus), `Ironhorse Med-Unit` (ambulance), `Ironhorse Ladder-1` (fire truck), `Ironhorse Tow-Master` (flatbed/hook tow truck), `Ironhorse Post-Box` (mail truck).
* **Two-Wheelers (3):** `Ironhorse Scoot-50` (downtown alley moped), `Ironhorse Dirt-250` (river bike trail dirt bike), `Ironhorse Super-Bike` (street sportbike).
