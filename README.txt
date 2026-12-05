========================================================================
 CRASH NITRO KART - NATIVE PC PORT
========================================================================

A native Windows port of Crash Nitro Kart (PlayStation 2, SLUS-20649),
built on the ps2-native-recomp engine. It is not an emulator: the game's
code is compiled to native x64 and runs directly on your PC.

This package DOES NOT CONTAIN ANY GAME FILE. It has no textures, audio,
video or level data. To play, you need YOUR OWN copy of the game.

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
 CONTROLS AND HOTKEYS
------------------------------------------------------------------------
The game reads whatever Windows reports as controller port 0:

  - A real Xbox controller works with no extra setup.
  - A generic controller also works when Windows sees it as an Xbox
    controller, including virtual/emulated Xbox pads created by
    controller-mapping software. No additional driver is needed.

  Keyboard        : W A S D = left stick / D-pad
                    Space, E, Q, F, Shift = game buttons
                    Esc = Start
                    F1  = show all commands on screen

  Hotkeys         : F5  = quick save      F8  = quick load
                    F11 = full screen     F2  = picture style

  Select + Start (on the controller) or F1 opens the quick menu:
    - Widescreen: toggles 16:9 (on by default)
    - Resolution: 1x, 2x, 3x or 4x
    - On-screen info: off, fps or detailed
    - Show keys: lists the commands
    - Controllers: tests the pad and changes keys

The window opens at 88% of the screen height in 16:9 (widescreen on by
default). F11 switches to full screen. If your monitor is 4:3, turn
Widescreen off in the quick menu.

Your choices (widescreen, resolution, on-screen info and key mappings)
are stored in keys.ini, next to the executable.

The game also saves to a memory card normally: the file
CrashNitroKart.ps2 is created next to the executable. Back it up if you
want to keep your progress.

------------------------------------------------------------------------
 MOVIES AND CUTSCENES
------------------------------------------------------------------------
The .sfd movies (intro, openings and track cutscenes) do not play. The
game's video player is not complete in the runtime used by this port:
it decodes a few frames and stops, leaving a black screen.

So the port makes the player answer "could not play" (the same path the
game uses when the file is missing), and the game moves on. As a result,
the game opens directly at the menu, without the videos.

The port also presses the buttons for you while the game is booting:
it leaves the attract scene and answers the "no save file" prompt
(continue without saving), stopping at the main menu. As soon as you
press any button, the port stops pressing by itself and the controller
is yours.

Everything else (menus, select, racing, HUD, sound) works normally.

------------------------------------------------------------------------
 REQUIREMENTS
------------------------------------------------------------------------
- Windows 10 or 11, 64-bit
- Video card with Vulkan or Direct3D 12
- Any x64 processor (the executable does not require AVX2)

Tested at 60 fps on a laptop with a Core i7-9750H and a GeForce RTX 2060.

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
    Expected: static loading screens run unthrottled to load faster.
    Gameplay returns to 60 fps.

------------------------------------------------------------------------
 CREDITS
------------------------------------------------------------------------
Recompiler and runtime: ps2-native-recomp (MIT), by exoteric33,
built on ps2-web-recomp (MIT), by Samir Nuri.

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
