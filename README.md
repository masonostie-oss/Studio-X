# Studio X

**The engine the Ostie Works X games are made with, and the workshop they are made in.** One name for both: a game made with
it can say "Made with Studio X". (This repo, the app's file and some code are still spelled Studio-X.)

- `ow-core/`: the engine's core (fixed-point maths, CRC-32, save logs, replays, and the Windows and DSi
  layers). This is the main copy; each game keeps a pinned copy. See `ow-core/README.md`.
- `studio/`: the workshop, Studio-X.exe: a Windows app that plays the games' DSi versions with both screens in one window and shows how
  close they are to the DSi's limits. See "Studio-X.exe" below.
- `docs/shared-rules.md`: the one page of rules every X-line game follows.
- `docs/ow-categories/`: the original design pack (9 docs). Where it disagrees with the shared rules, the rules win.

GitHub checks ow-core on every push (Actions tab, "ow-core"). Every push to Voxel X also plays its heavy scenes here, see
"A game's own checks" below.

Studio-X.exe opens Voxel X 2.0, its older versions 1.1 and 1.0, and Ironfall (Unit-X).

Games: [Voxel-X](https://github.com/masonostie-oss/Voxel-X), Unit-X, Civil-Cities-X, with Civil-Auto-X, Spar-X and Supers-Rise planned.

## Studio-X.exe

<p align="center">
  <img src="docs/img/pc-and-dsi.png" width="49%" alt="Voxel X's DSi version and PC version side by side, on the same river">
  <img src="docs/img/creatures.png" width="49%" alt="The creature viewer with a cow, its size beside you and what it costs the DSi">
  <img src="docs/img/stress-test.png" width="49%" alt="The stress test's table: seven heavy scenes and how close each is to the DSi's limits">
  <img src="docs/img/numbers.png" width="49%" alt="The Numbers tab: walking speed, jump, gravity and more as sliders beside the game">
</p>
<p align="center"><sub>Version 4 with Voxel X 1.9.8. The frame rates in these pictures are a PC's, not a DSi's.</sub></p>

**Get it:** Actions tab, "studio", the newest run with a green tick, then "Studio-X-windows" at the bottom of the page.
Unzip it and open Studio-X.exe. `README.txt` in the zip has the controls, the bars and what is an estimate. To look at a
Voxel X branch in progress, use "Run workflow" on that page and type the branch's name.

**What it does:** a game picker, a preview with live budget bars, a texture viewer (PC, DSi and 16 colours), a stress test
that plays a game's heaviest scenes and names what is near a limit, a before and after with two versions side by side,
pictures and clips of both screens, and a viewer for saved worlds that only reads them. Version 2 adds:

- **Scenes:** pick a place, a time, the weather, what you carry and which creatures are there, and be there. It opens in a
  practice world, never one of yours. "Check them all" opens every one and makes sure it came out as picked.
- **Replays:** record a stretch of play, then have any version play it again by itself. It lists what came out another way,
  to the second, and shows the two versions side by side from just before it.
- **The bug button:** a line on what looked wrong, the picture, the world and at least your last minute, in one .zip that
  plays again when dropped on the window.

Version 3 adds the **Numbers** tab: how the game plays as sliders beside it (speed, jump, gravity, hunger, damage), and its
creatures, blocks, items and recipes as tables to sort, search and change, all while it runs. "Save your changes" writes a
text file with each change in words and in the game's own values. Replays keep the numbers they were played with, and can be
checked with yours to see what they do.

Version 4 looks closer:

- **PC + DSi:** the game's PC version beside the DSi one, in the same world. You play the DSi side and the PC follows every
  move; a light stays green while the two worlds match. Menus are clicked through on each side by itself. A replay can be
  checked on, and watched beside, the PC version too.
- **Creatures:** every creature the game has, turning on a stage, in each of its poses, as the DSi or the PC shows it. Next
  to it its size beside you, and what one costs the DSi. New creatures show up by themselves.

**How it works:** each game is a library in the `games` folder, built from the game's own DSi front end
(`plat/ds/main.c`) and core, unchanged. In place of libnds it is compiled against `studio/nds`, a small stand-in DSi: the
3D hardware's matrices, culling, clipping and limits, texture memory by bank, screens, buttons, stylus, sound, timers and
a counted 16 MB. So the picture and the numbers come from what the game really sends a DSi, and no game holds any tool
code. The app itself uses only ow-core's window, canvas and menus.

**Replays, inside:** a replay is the world it began in plus every tick's input in the game's own words, not buttons, cut into
pieces of about half a minute that each start from their own saved world. What is compared is a list of facts a player would
notice (`SxFact`), once a second, never a checksum of the game's insides. While a game plays, the last pieces are always
kept for the bug button, which saves the game every half minute.

**Numbers, inside:** a game that keeps its numbers in one list (Voxel X's `core/numbers.h`) has them as constants. Only the
copy built for Studio X makes them variables, so nothing ships in the game. The game's `game.c` gives them out as `SxTable`s:
rows, columns, lowest, highest, unit. The app knows what is normal by reading them all when the game opens.

**The PC version, inside:** the game's own `plat/win/main.c`, unchanged, compiled against `studio/pc`: a stand-in window,
clock, sound and OpenGL 1.1 that draws in memory. It joins from the save the replay recorder has just made and is handed
the same ticks, live, so it is a replay that never lags. The facts replays compare are compared here once a second.

**Creatures, inside:** the game's `game.c` puts one creature on a small lawn in a copy that gets no ticks, so nothing moves but
what a pose moves. The cost is the DSi's own count with it there, minus the count without, from eight sides, the most of them.

**Build it:** `make -C studio windows LIBS="voxel-x=voxel_x:/path/to/Voxel-X ironfall=ironfall:/path/to/Unit-X"` (MinGW),
and `test` in place of `windows` for the checks. List a game more than once, from different checkouts, to compare versions.
`studio/build/test_studio studio/build/host - "Voxel X"` prints the stress test's numbers as text, without a window. `studio/build/test_play studio/build/host replay BUG.zip` plays
a bug's file (or a replay's folder) on every version there and says what differs, and with `VERSION changes.txt` after it, what a saved list of numbers does to it; `... scenes` checks every ready scene.
`studio/build/test_numbers studio/build/host list` prints every number there is. `studio/build/test_pair studio/build/host` plays every ready
scene on DSi and PC side by side and prints what each creature costs.

**A game's own checks:** `studio/tools/heavy.sh voxel_x /path/to/Voxel-X origin/main` plays the game's heavy scenes on the
stand-in DSi without a window and compares them with the version named last. It fails when a scene passes one of the DSi's
limits (memory, textures, vertices, polygons, the time the 3D engine needs, the game's own meters), drops shapes, stops or
crashes, and says which limit and which scene. Coming within 15% of a limit, growing by 5 points of one, or 10% more time in
the game's code is only a note. Voxel X's GitHub checks run it on every push, in the job "heavy scenes", with the table on the
run's page. It takes the branch of this repo with the same name as the game's branch if there is one, and `main` if not: when a
game change needs a change here, give both branches one name and merge this one first. The numbers are counts, not a real
DSi's speed: the speed test on a DSi still decides.

**Add a game:** a folder in `studio/games` with a `game.mk` (which files its DSi version is made of) and a `game.c` that
fills in an `SxGameInfo`: its name, and as much as it has of its own meters, pictures, heavy scenes, saved worlds, replays,
scenes to jump to, numbers to change and creatures to look at. If its `game.mk` also names a `PC_FRONT` and `PC_SRC`, its PC
version is built next to it as `<name>-pc`. Tabs it has nothing for say so. Nothing in the app knows any one game. If the game uses a part of libnds that isn't in
`studio/nds` yet, the build names it.
