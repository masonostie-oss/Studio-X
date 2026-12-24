STUDIO-X

A workshop for the X games. It runs their DSi versions on your PC, shows both
screens in one window, and shows how close each game is to the DSi's limits.

START
  Unzip everything, then open Studio-X.exe. Keep the "games" folder beside it.
  Windows may warn that it doesn't know the app: More info, then Run anyway.

THE TABS
  Games         pick a game, and which version of it
  Play          both screens, and the budget bars
  PC + DSi      the PC version beside the DSi one, in the same world
  Numbers       change how the game plays, its creatures, blocks, items and
                recipes, while you play
  Creatures     every creature up close, how big it is, what it costs the DSi
  Scenes        jump to a place, a time, a kit, some creatures. Save your own
  Replays       play a recording again on any version, and see what changed
  Before/after  two versions side by side on the same buttons. "Stress test both"
                shows what the newer one costs
  Stress test   plays the game's heaviest scenes by itself and lists what's near
                or past a limit, and in which scene
  Textures      every picture as the PC and the DSi have it, and in 16 colours
  Worlds        your saved worlds as a map. Drag to move, wheel to zoom

CONTROLS
  D-pad           arrows or W A S D
  A, B            Space, Shift
  X, Y            R, F
  L, R            Q, E
  START, SELECT   Enter, Tab
  Stylus          mouse on the bottom screen
  F5, F6          restart, pause
  F7              start or stop a replay
  F8              report a bug
  F9, F12         start or stop a clip, take a picture
  F11             full screen

PC AND DSI
  Play the DSi side on the left, as in the Play tab. The PC version on the right
  follows every move. The light is green while the two worlds match: where you are,
  health, what you carry, creatures, blocks near you. If they ever stop matching it
  turns red and says what went first, and when. Then what's left to compare is how
  they look. "DSi up here" puts the DSi's picture where the PC's is, to flip between.
  Menus aren't shared. "PC bag" and "PC menu" open and close the PC version's, and
  the mouse works in them. The world goes on behind an open menu.
  "Start over" lets the PC version join again. F12 takes a picture of both.
  On a slow PC the right side draws every other picture.
  In the Replays tab, "Check on version" has each version's PC side too.

CREATURES
  Pick one with the mouse or the up and down arrows. It turns by itself, or drag it.
  The wheel goes closer and further. Under it are its poses, and a button to see it
  as the PC version draws it. The two boxes are you and the creature at the same
  scale. "One costs" is what the DSi needs for one of them up close, and under it how
  many of those would fill a whole DSi picture, with no ground at all.

NUMBERS
  "How it plays" has a slider for each number: walking, jumping, gravity, hunger,
  damage and more. Move one and you feel it right away. The grey tick is where the
  game has it, and "x" puts it back. Creatures, Blocks, Items and Recipes are tables:
  click a column's name to sort, click a number to change it, click it again to type
  one. Search finds a row by name.
  "Save your changes" makes a small text file in the "numbers" folder. Send it to have
  them put into the game, or drop it on the window to use them again. "Bring back the
  last" takes the newest one. Close with changes not saved and they are kept in a file
  too. The game's own files never change here.
  Your numbers go along to a scene and to another version that has them. A replay
  remembers the numbers it was played with. In the Replays tab, switch "The game's
  numbers" to "Your numbers" to see what yours do to an old replay.
  New health is for creatures that appear after, new light for blocks you place after.
  A world you play with changed numbers is still your world: use a scene to try things.

SCENES
  Pick from the list, or change any row with < and > or the wheel, then "Go there".
  It opens in a practice world, so your own worlds and the game you had open stay as
  they were. "Back to your own worlds" in the Play tab closes it. Your scenes are
  kept in scenes.txt by name, so they still work when a new version adds things.

REPLAYS
  In the Play tab press "Record replay" (F7), play a bit, and press it again. In the
  Replays tab pick the version to check it on. It plays by itself, much faster than
  you did, and compares what you would notice, once a second: where you are, health,
  hunger, what you carry, creatures, blocks near you, the time and the weather.
    same      it all came out alike
    changed   it lists what, and from which second. "Watch where it changed" plays
              both versions side by side from just before it. If the change was
              meant, "This is right now" makes the new one the one to compare with
    broke     it stopped, got stuck, or went over a DSi limit
  They are kept in the "replays" folder. A world made by a newer version may not
  open in an older one, and then it says so.

REPORTING A BUG
  Press "Report a bug" (F8) when something looks wrong. The game waits while you
  write a line about it. It makes one .zip in the "bugs" folder with the picture,
  your line, the world, and your moves from at least the last minute (or since you
  opened the world), so it can be played again and fixed. Drop it on the window to
  see it again. It works for what happens here, not for what happens on your DSi.
  So that those moves are always there, a game played here saves every half minute.

PICTURES AND CLIPS
  They go in the "captures" folder, at twice the DSi's size: both screens one over
  the other, side by side, or the top one alone. Clips are .avi files with sound,
  which video editors open. They are big, up to about 350 MB a minute with both
  screens, and a clip ends by itself at about 5 minutes.

YOUR WORLDS
  The "sd" folder stands in for the DSi's SD card. To open a DSi world here, copy
  the voxel-x folder from your SD card into it. Work on a copy: a world opened in
  a newer version of the game may not open in an older one.
  The Worlds tab only reads. You can also drop a world's folder on the window, from
  an SD card or from the PC game.
  Scenes, checks, the stress test and the before and after use their own cards (the
  sxtmp folders and sxlast, gone when you close Studio-X), never your worlds.

THE BARS
  Green is fine, amber is 85% of the limit, red is 97% or more. The white tick is
  the most used so far.

  Memory      the program and everything it holds, of the DSi's 16 MB
  Program     code and fixed data, which must fit in 3.5 MB
  Textures    video memory the game set aside for pictures
  Vertices    corners the DSi keeps for a frame, after dropping what can't be seen
  Polygons    the same for whole shapes
  others      the game's own, such as Voxel X's ground shapes

  Past the vertex or polygon limit a DSi leaves shapes out, and so does this.

WHAT IS AN ESTIMATE
  Textures, vertices and polygons are counted from the game's own DSi code, by
  the DSi's rules. Memory is worked out on the PC and should be close. Program
  is the real DSi build's size, or says "estimate". "3D engine" is how much of a
  frame the 3D chip needs to take in the scene, by the published timings. "Game
  code" is this PC's time in the game's own code, only good for comparing scenes
  and versions. Nothing here was measured on a DSi, colours and edges are close
  but not exact, and the speed is your PC's.
