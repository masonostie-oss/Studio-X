# Spar X (formerly *Spar* / *Ostie Clash* / *Crucible*): Complete Design

**Publisher:** Ostie Works · **Engine:** `Studio-X` / `ow-core` (C99)  
**Platforms:** PC (`1080p–4K`, `60–120+ FPS`) & Nintendo DSi (`256×192` dual-screen, **Locked `60 FPS`**) + Future Consoles  
**Saves:** `spar.ows` (Card Roster, Levels, Promotions, Gear) + Automatic Cross-Save Import from `city.owc`, `garage.owg`, `profile.owf`, `.oww`

---

## 1. High Concept & Design Pivot
* **Initial Concept:** Originally pitched as a 1:1 recreation of *Injustice: Gods Among Us* (iOS) with 3v3 touch-screen swiping/tapping on the DSi bottom screen.
* **Finalized Direction (User Pivot):** Moved completely **away from touch controls** into a **classic Mortal Kombat-style 2.5D 2v2 tag-team arcade fighter** played strictly on physical buttons, while keeping **every great *Injustice* Mobile progression system** (collectible Character Cards, Variants, Passives, Leveling, Elite Promotions, Gear Cards, Ladders, Survivor Mode)—with **zero microtransactions and zero energy timers**.

### Core Design Pillars
1. **Locked 60 FPS Arcade Precision on DSi:** Only 2 active fighters + 1 compact 2.5D stage render at once (plus a 1-second Assist pop-in), letting each fighter use `~550–650` triangles inside the DSi's `2,048`-tri GX cap with `~600` triangles left for multi-layered animated stages.
2. **Classic Physical-Button MK Feel + 2v2 Tag/Assist:** Crisp D-pad directional specials, dedicated hold-to-block (`R`), instant 2v2 tag swaps (`L`), and *MK1* Kameo-style mid-combo Assist Strikes (`Forward + L`).
3. **True Ostie Works Universe Crossover:** Unites characters, stages, and Gear across **Civil Cities X**, **Supers Rise**, **Unit X**, **Voxel X**, and classic **OQ 85** titles—automatically importing your custom 64-byte protagonist directly from `city.owc`.

---

## 2. Classic MK 2.5D Control Scheme (Zero Touch Required)
Maps 1:1 across DSi physical buttons and PC gamepads/keyboards via `OWL_EVT_*`:

| Input (DSi / Gamepad) | Combat Action |
| :--- | :--- |
| **D-Pad Left / Right** | Walk / Dash forward & back; input classic directional specials (`Down-Forward + Y`, `Back-Forward + A`, etc.). |
| **D-Pad Up / Down** | Jump / Crouch; classic Uppercut (`Down + Y`) and Sweep (`Back + B`). |
| **Y / X** | High Punch / Low Punch (or Heavy). |
| **A / B** | High Kick / Low Kick. |
| **R (Hold)** | Dedicated classic MK Block (`R + Direction` to roll/escape). |
| **L (Tap)** | **2v2 Tag Swap** — switches in your 2nd card fighter with a cinematic **Tag-In Attack**. |
| **Forward + L** | **2v2 Assist Call** — summons your 2nd fighter for a quick mid-combo Kameo-style **Assist Strike** without swapping out. |
| **L + R (Full 3-Bar Meter)** | **Super Move** — X-Ray / *Injustice*-style cinematic finisher (`< 4 KB` real-time cutscene timeline). |
| **DSi Bottom Screen** | **Pure Arcade HUD (Zero Touch):** 2v2 health & power bars, active Card Passives, Gear procs, combo damage counter, and a live **Move List** cheat sheet for your active fighter. |

---

## 3. *Injustice* Mobile-Style Card & Gear Progression (`spar.ows`)
100% earned through gameplay—zero paywalls, zero gacha money sinks, zero waiting timers:

* **Card Rarity Tiers:** **Bronze**, **Silver**, **Gold**, and **Metal**.
* **Character Variants & Signature Passives:** Every fighter has multiple collectible variants featuring distinct *PEAK*-style outfits and unique passive abilities:
  * ***Solari — Solar Exile* (Gold):** Specials ignite opponents for burning damage-over-time (DoT).
  * ***Rico — Heist Boss* (Gold):** Starts every match with +1 bar of Super Meter.
  * ***Drive-Thru Guy* (Bronze):** Joke card with an unbreakable/stubborn command-grab passive.
  * ***Archon — Prime Shell* (Metal):** Gains temporary armor after blocking 3 consecutive hits.
* **Leveling, Promotions & Moves:**
  * Level **1–50** through match XP.
  * **Elite Promotions (`E0–E7`)** via duplicate card pulls or earned Fight Credits.
  * Upgradable **Special 1**, **Special 2**, and **Super Move** slots, plus **Support Cards**.
* **Gear Cards (3 Slots per Fighter):** Collectible, fuse-and-evolve universe items:
  * ***Macro Center Scanner*:** +Crit Chance & Unblockable Basic Attack chance.
  * ***OWA Turbocharger*:** +25% Power Generation on hit and block.
  * ***UNIT-85 Power Cell*:** Grants an energy shield on 2v2 Tag-In.
  * ***Crag's Magma Gauntlets*:** Heavy attacks deal splash damage, +Unblockable Heavy chance, and extra hit-stop stun.
* **Cross-Save Unlocks:** Sniffing `city.owc`, `garage.owg`, `profile.owf`, or `.oww` on the SD card/PC folder automatically awards exclusive crossover Gold cards and Gear (and imports your custom protagonist live).

---

## 4. Complete Crossover Roster & Interactive 2.5D Stages

### Playable Fighters & Variants
* **From *Supers Rise* (formerly *Protocol Zero*):**
  * **Solari** (Fire & Greatsword)
  * **Vector** (Plasma Exo-Rig)
  * **Bastion** (Kinetic Chakram)
  * **Crag** (Tectonic Geothermal Bruiser)
  * **Archon** (*Prime* / *Swarm* / *Siege* shell variants)
  * **Ruin** (*Leashed* / *Unchained* variants)
* **From *Civil Cities X* (formerly *Superior MI*):**
  * **Your Custom Protagonist** (live 64-byte `PlayerAppearance` import from `city.owc`)
  * **Rico** (Wrench/Brawler, Heist Boss variant)
  * **Devon** (Tech/Gadgets)
  * **Sterling Vance** (Suit/Goons)
  * **Drive-Thru Guy** (Joke Bronze card)
  * **32-Byte Creatures** (playable / Assist / Gear cards)
* **From *Unit X* (formerly *IronFall*):**
  * **Frontier Pilot** (*Grapple* / *Stim* / *Phase* variants)
  * **Syndicate Merc**
  * **`UNIT-85`** (Boss / orbital-drop Super Move cameo)
* **From *Voxel X* (formerly *OstieCraft*):**
  * **Voxel Knight / Builder** (Gold unlock via *Voxel X* milestones)
* **Classic Retro OQ 85 Variants:**
  * Pixel/blocky **Jumper 85** and **Monster 85** variants

### Interactive 2.5D Stages
1. ***Wright × Superior Downtown*** (sunset Alma traffic passing in the background)
2. ***Macro Center Parking Lot***
3. ***Pine River Bridge***
4. ***Unit-X Orbital Foundry***
5. ***Archon's Iron Citadel***
6. ***Voxel Cavern***

---

## 5. Modes, Deterministic Rollback Netcode & Implementation Status
* **Game Modes:**
  1. **Arcade Ladders:** Classic tiered towers across all universe stages culminating in boss fights against **Archon** or **Sterling Vance**.
  2. **Survivor Mode:** Escalating 2v2 endurance runs with persistent HP between rounds—cash out anytime for rare Gear Cards and Promotion Tokens.
  3. **Offline Challenge Ladders:** 5-stage rotating/unlockable offline towers rewarding featured Gold and Metal variants.
  4. **2P Local / LAN / Tailscale Versus:** Includes a **"Fair / Tournament" toggle** that normalizes card levels and Gear stats for balanced competitive couch or PC ↔ DSi matches.
* **Netcode & Studio-X Tools:** Every move runs on exact integer `fx32` frame counts (startup, active, recovery, hit-stop, block-stun, pushback), enabling lightweight **GGPO-style rollback netcode** over DSi Wi-Fi/PC and visual authoring via Studio-X's **Combat & Frame-Data Inspector** (`ed_combat.cpp`).
* **Current Status & Next Steps:** Cartridge skeleton (`games/spar/spar.c`) passes `ow-verify` at `90–100 / 2,048` tris and `4 KB` arena (`60 FPS` DSi target) and imports `city.owc` appearance. Next steps: build full integer frame-data/hitbox/hurtbox state machine, directional specials, 3-bar Super Moves, full Bronze/Silver/Gold/Metal card & Gear data tables, Arcade/Survivor/Challenge ladders, and `fx32` GGPO rollback.
