# Studio-X

Home of the Ostie Works X line's shared pieces.

- `ow-core/`: the shared engine core (fixed-point maths, CRC-32, save logs, replays, and the Windows and DSi
  layers). This is the main copy; each game keeps a pinned copy. See `ow-core/README.md`.
- `studio/`: Studio-X.exe, a Windows app that plays the games' DSi versions with both screens in one window and shows how
  close they are to the DSi's limits. See "Studio-X.exe" below.
- `docs/shared-rules.md`: the one page of rules every X-line game follows.
- `docs/ow-categories/`: the original design pack (9 docs). Where it disagrees with the shared rules, the rules win.

GitHub checks ow-core on every push (Actions tab, "ow-core").

Games: Voxel-X, Unit-X, Civil-Cities-X, with Civil-Auto-X, Spar-X and Supers-Rise planned.

## Studio-X.exe

**Get it:** Actions tab, "studio", the newest run with a green tick, then "Studio-X-windows" at the bottom of the page.
Unzip it and open Studio-X.exe. `README.txt` in the zip has the controls, the bars and what is an estimate. To look at a
Voxel X branch in progress, use "Run workflow" on that page and type the branch's name.

**What it does:** a game picker, a preview with live budget bars, a texture viewer (PC, DSi and 16 colours), a stress test
that plays a game's heaviest scenes and names what is near a limit, a before and after with two versions side by side,
pictures and clips of both screens, and a viewer for saved worlds that only reads them.

**How it works:** each game is a library in the `games` folder, built from the game's own DSi front end
(`plat/ds/main.c`) and core, unchanged. In place of libnds it is compiled against `studio/nds`, a small stand-in DSi: the
3D hardware's matrices, culling, clipping and limits, texture memory by bank, screens, buttons, stylus, sound, timers and
a counted 16 MB. So the picture and the numbers come from what the game really sends a DSi, and no game holds any tool
code. The app itself uses only ow-core's window, canvas and menus.

**Build it:** `make -C studio windows LIBS="voxel-x=voxel_x:/path/to/Voxel-X ironfall=ironfall:/path/to/Unit-X"` (MinGW),
and `test` in place of `windows` for the checks. List a game more than once, from different checkouts, to compare versions.
`studio/build/test_studio studio/build/host - "Voxel X"` prints the stress test's numbers as text, without a window.

**Add a game:** a folder in `studio/games` with a `game.mk` (which files its DSi version is made of) and a `game.c` that
fills in an `SxGameInfo`: its name, and as much as it has of its own meters, pictures, heavy scenes and saved worlds. Tabs
it has nothing for say so. Nothing in the app knows any one game. If the game uses a part of libnds that isn't in
`studio/nds` yet, the build names it.
