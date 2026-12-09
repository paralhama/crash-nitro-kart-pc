========================================================================
 CRASH NITRO KART - NATIVE PC PORT
========================================================================

A native Windows port of Crash Nitro Kart (PlayStation 2, SLUS-20649),
built on the ps2-native-recomp engine. It is not an emulator: the game's
code is compiled to native x64 and runs directly on your PC.

This package DOES NOT CONTAIN ANY GAME FILE. It has no textures, audio,
video or level data. To play, you need YOUR OWN copy of the game.

This is an EXPERIMENTAL port and not the final version of the project.
It plays from the first menu to the end of a race, including four-player
split screen, but it is not a finished product: the first visit to a
track pauses while the port translates a piece of the game, the
four-player race does not hold 60 fps on every machine, and the
internals still change between releases. Keep a copy of your memory
card save.

A second port, in a new repository, is planned from the lessons of this
one: performance first (a locked 60 fps in four-player split screen),
then mods (models, textures, music, rules), and online play if those
work out. This repository stays as the reference version for the game.

------------------------------------------------------------------------
 HOW TO PLAY
------------------------------------------------------------------------
1. Make an image (ISO) of YOUR PS2 disc.
   - .iso, .bin and .img are supported.
   - If you already use PCSX2, you can use the same image.

2. Put the image inside this folder:

        PUT_ISO_HERE

   (it sits next to CrashNitroKart.exe)

3. Double-click:

        CrashNitroKart.exe

   (or play.bat: it does the same and shows the messages in a console
   window, which helps when something goes wrong)

The port reads the image directly from the file: nothing is copied,
extracted or sent anywhere. There is no installation and no long first
run.

------------------------------------------------------------------------
 WHAT'S NEW IN v1.6
------------------------------------------------------------------------
- Four players at once, through the emulated multitap on controller port
  1. No setting: players 3 and 4 simply join on the "PRESS START" screen.
- A four-player race went from 26 fps to 55-59 fps on the reference
  machine, with no picture change:
  - the vector unit runs with SSE4.1;
  - the masked VIF UNPACKs take a vector path;
  - 16-pixel screen tiles instead of 8 (a quarter of the tile lists);
  - the tile lists are built on a helper thread, beside the drawing;
  - the "does this texture read what the batch already drew" test is a
    page lookup, not a walk over every range per shape;
  - a repeated setup is found by index, not by a 40-word comparison per
    shape;
  - a triangle outside the scissor is dropped in its set-up, before its
    rectangle and corners are built;
  - the shape record is not cleared for triangles, and the common texture
    rectangle case is read from the words themselves.
- The whole engine source is in the repository (engine/), with the build
  and packaging scripts.
- Drawing-thread tools for measurements: PS2_PROFILE_WINDOW and
  PS2_DRAW_TIME.
- Documentation for players, developers and assistants: README.md,
  README.txt, AGENTS.md, docs/HISTORY.md, docs/TESTING.md,
  docs/ROADMAP.md and BUILD.md.

------------------------------------------------------------------------
 CONTROLS AND HOTKEYS
------------------------------------------------------------------------
The game reads whatever Windows reports as controller port 0:

  - A real Xbox controller works with no extra setup.
  - A generic controller also works when Windows sees it as an Xbox
    controller, including virtual/emulated Xbox pads created by
    controller-mapping software. No additional driver is needed.
  - With no controller connected, the keyboard is player 1 and line 1
    of the Controllers page reads Keyboard. A single controller is
    always placed on port 1, so it is player 1.

  Keyboard        : W A S D = left stick / D-pad
                    Space, E, Q, F, Shift = game buttons
                    Esc = Start
                    F1  = quick menu

  Hotkeys         : F5  = quick save      F8  = quick load
                    F11 = fullscreen      F2  = image filter

  Select + Start (on the controller) or F1 opens the quick menu:
    - Widescreen: toggles 16:9 (on by default)
    - Resolution: 1x, 2x, 3x or 4x
    - Intro and cutscenes: off (default, straight to the menu) or on
      (plays the intro and cutscenes at the next start)
    - On-screen info: off, fps or detailed
    - Controllers: the pad picture, with a purple mark on every button
      that has a key and a red X when it has none. Left-click a mark
      (or press Enter on a line) and then press a keyboard key, a mouse
      button, a button of the pad, a trigger or a stick direction;
      right-click a mark to clear it. "Clear all keys" and "Put back the
      default keys" are below the picture. If a button already belongs
      to another action, it is taken from that action; the old action
      keeps its other keys, or shows a red X when it has none. The line
      of the controller being pressed gets a steady green frame. Click a
      controller line (1-4) or press TAB to choose it. Every controller
      in joy.cpl is listed, including plain USB joysticks; with no
      controller, line 1 reads Keyboard.
      Pad inputs are stored in keys.ini as Pad A, Pad B, Pad X, Pad Y,
      Pad Back, Pad Start, Pad L1, Pad R1, Pad L3, Pad R3, Pad D-pad
      Up/Down/Left/Right, Pad LT, Pad RT, and Pad Left/Right Stick
      Up/Down/Left/Right.

The window opens at 88% of the screen height in 16:9 (widescreen on by
default). F11 switches to fullscreen. If your monitor is 4:3, turn
Widescreen off in the quick menu.

Your choices (widescreen, resolution, cutscenes, on-screen info and key
mappings) are stored in keys.ini, next to the executable.

The game saves to a memory card normally: the file CrashNitroKart.ps2 is
created next to the executable. Back it up if you want to keep your
progress. On a first start the port opens at the main menu right away;
once a save exists, the game boots normally and the save opens the menu.

------------------------------------------------------------------------
 MULTIPLAYER
------------------------------------------------------------------------
Multiplayer works with up to 4 players at the same time, with no setting:
the runtime emulates Sony's multitap on controller port 1, so all four PS2
controller ports the game expects are there. The pads are players 1 to 4 in
the order Windows reports them; the keyboard is player 1 when no pad is
connected.

To start a four-player race: MULTIPLAYER -> RACE MODE -> SINGLE RACE ->
track, then press START on each controller on the "PRESS START BUTTON TO
JOIN!" screen (one at a time is easier) and START GAME!!!.

A four-player split screen is the heaviest thing the port draws: it runs at
55-59 fps instead of the 60 fps of a single race.

------------------------------------------------------------------------
 INTRO AND CUTSCENES
------------------------------------------------------------------------
The .sfd videos (intro and track cutscenes) play. The game's video
player was fixed in the engine used by this port.

By default, the intro and cutscenes are OFF: the port hides their files,
the game takes its own "could not play" path and opens directly at the
menu. This keeps the start fast and skips the long intro.

To watch them, open the quick menu (F1), set Intro and cutscenes to on
and start the game again. The next start plays the intro and shows the
cutscenes. The choice is stored in keys.ini (cutscenes = on / off; older files say
movies).

Everything else (menus, select, racing, HUD, sound) works normally.

------------------------------------------------------------------------
 REQUIREMENTS
------------------------------------------------------------------------
- Windows 10 or 11, 64-bit
- Video card with Vulkan or Direct3D 12
- Any x64 processor (the executable does not require AVX2)

Tested at 60 fps on a laptop with a Core i7-9750H (6 cores, 12 threads),
32 GB of RAM and a GeForce RTX 2060, Windows 11 with Direct3D 12. A
four-player split-screen race runs at 55-59 fps on the same machine.

------------------------------------------------------------------------
 COMMON PROBLEMS
------------------------------------------------------------------------
"No disc image found"
    The ISO is not in PUT_ISO_HERE, or the extension is not .iso/.bin/.img.

The screen stays black for a few seconds the first time you enter a new
track
    This is normal: the port is translating a piece of the game's code
    that it did not know yet. It caches the result and does not repeat it.

It closes or shows an error
    Run play.bat and read the message in the console window.
    The log is also written to logs\ next to the executable.

Stuck on "NO SAVE FILE PRESENT"
    Use the D-pad to choose CONTINUE WITHOUT SAVE (or YES to create a
    save) and confirm.

Very high fps on loading screens
    Expected: static loading screens run unthrottled to load faster, and
    the first frame after the load is already back at 60 fps.

------------------------------------------------------------------------
 CREDITS
------------------------------------------------------------------------
Recompiler and runtime: ps2-native-recomp (MIT), by exoteric33,
built on ps2-web-recomp (MIT), by Samir Nuri.

Fixes and measurements that are about the engine rather than this game
belong upstream, and are welcome there:

  https://github.com/exoteric33/ps2-native-recomp
  https://github.com/snuri00/ps2-web-recomp

For this port, open an issue with the log from logs\ and, for a picture
problem, a screenshot:
  https://github.com/paralhama/crash-nitro-kart-pc/issues

------------------------------------------------------------------------
 LEGAL NOTICE
------------------------------------------------------------------------
This project does not distribute, host or encourage the distribution of
copyrighted material. The executable is a recompilation of the game's
code made for preservation and interoperability, and only works together
with a legitimate copy of the game that you own. No game file is
uploaded, downloaded or shared by this package.

Crash Nitro Kart is a trademark of Activision. PlayStation 2 is a
trademark of Sony Interactive Entertainment. This project is not
affiliated with either company.
