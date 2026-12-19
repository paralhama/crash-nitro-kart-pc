# Crash Nitro Kart - Native PC Port

> [!IMPORTANT]
> **This port is currently on hold at version 1.6.** I wasn't able to make much further progress with this approach, so I decided to keep version 1.6 as the latest available release. The game is playable, but the frame rate can be unstable, especially in four-player split-screen mode.
>
> I decided to keep this version available so people can continue playing it. Meanwhile, I have moved on to a new project focused on performance improvements, mods and additional features:
> [CNK_Recomp_ps2](https://github.com/paralhama/CNK_Recomp_ps2).

![Platform: Windows 64-bit](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-blue)
![Graphics: Vulkan / Direct3D 12](https://img.shields.io/badge/graphics-Vulkan%20%7C%20Direct3D%2012-green)
![Not an emulator](https://img.shields.io/badge/type-native%20recompilation-orange)

A native Windows port of **Crash Nitro Kart** (PlayStation 2, disc serial `SLUS-20649`), built with the [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) engine.

> **This is not an emulator.** The game's executable (ELF) is translated to C++ and compiled into native x64 code that runs directly on your PC.
>
> **This repository contains no game files.** You need your own copy of the disc.
>
> **Status: experimental, and not the final version.** The port works from the
> menu to the end of a race, including four-player split screen, but a second
> port is planned in a new repository, built around performance first, then
> mods, then online play if those work out. See [Project status](#project-status).

---

## Table of contents

- [Project status](#project-status)
- [Features](#features)
- [What's new in v1.6](#whats-new-in-v16)
- [Where this is going](#where-this-is-going)
- [Where this is going](#where-this-is-going)
- [Quick start](#quick-start)
- [Requirements](#requirements)
- [Controls and hotkeys](#controls-and-hotkeys)
- [Multiplayer](#multiplayer)
- [Quick menu](#quick-menu)
- [Saving your progress](#saving-your-progress)
- [Intro and cutscenes](#intro-and-cutscenes)
- [Troubleshooting](#troubleshooting)
- [How it works](#how-it-works)
- [Repository layout](#repository-layout)
- [For developers](#for-developers)
- [Contributing](#contributing)
- [Credits](#credits)
- [Legal notice](#legal-notice)

---

## Project status

This is an **experimental port**, and it is not the final version of the
project.

- It is complete enough to play: menus, memory card saves, widescreen,
  cutscenes, 60 fps in single player and a four-player split screen.
- It is still a first attempt. The first visit to a track pauses while the
  recompiler translates a piece of code, the four-player split screen runs at
  55-59 fps on the reference machine instead of a locked 60, and the internals
  still change between releases. Keep a copy of your memory card save.
- A **second port is planned in a new repository**, with the lessons of this
  one: performance first (a locked 60 fps in four-player split screen, with the
  drawing work spread over the cores), then mods (models, textures, music,
  rules), then online play if the first two work out. That is where the larger
  changes will land. This repository stays as the reference implementation and
  keeps the game-specific work: the translation, widescreen, the multitap, the
  built-in menu snapshot and the cutscene handling.

If you are looking for the final version, this is not it yet. It is the version
that proves the approach works, and the base for the next one.

---

## Features

- **Native execution** - no CPU emulation: the game's code is recompiled to native x64. The PS2 hardware (graphics, audio, I/O) is reimplemented by the runtime.
- **Four-player split screen** - the multitap is emulated, so four pads race at once with no setting.
- **Widescreen 16:9**, enabled by default and toggleable in-game.
- **60 fps in single player**, capped; the four-player split screen runs at 55-59 fps on the reference machine.
- **Internal resolution scaling** - 1x, 2x, 3x or 4x.
- **Vulkan or Direct3D 12** rendering backend.
- **Fast boot and fast loading** - with cutscenes off the menu opens in a few seconds from the built-in snapshot; static loading screens run unthrottled, then gameplay returns to 60 fps.
- **Direct boot to the main menu** - a menu snapshot built into the executable opens the game instantly on a first start; the intro and cutscenes can be enabled in the quick menu.
- **Controller support** - Xbox controllers work out of the box, and any pad that Windows lists in `joy.cpl` is shown on the Controllers page, including a plain USB pad SDL has no layout for. Click a button on the pad picture to change its key.
- **Quick save / quick load** hotkeys.
- **On-screen performance info** (fps, or a detailed CPU / GPU / memory / audio view).
- **No installation** - extract, add your ISO and play. Nothing is copied, extracted or sent anywhere; the image is read directly from the file.

---

## What's new in v1.6

- **Four players on one screen.** The runtime emulates Sony's multitap on
  controller port 1 (`engine/runtime/src/iop/sio2.cpp`), so all four PS2
  controller ports the game expects are there and players 3 and 4 can join with
  no setting. One pad is still player 1, and the keyboard is player 1 when no
  pad is connected.
- **A four-player race went from 26 fps to 55-59 fps** on the reference
  machine, without a picture change:
  - the vector unit is compiled for SSE4.1, which removes a floating-point
    environment switch per program;
  - the masked VIF UNPACKs (half of the data this game sends to the vector
    unit) take a vector path instead of one lane at a time;
  - the runner draws on 16-pixel screen tiles instead of 8: the same pictures,
    with a quarter of the tile lists to build;
  - the tile lists are built on a helper thread, so the drawing thread goes on
    with the next batch (22.4 ms a frame became 19.4 ms);
  - the "does this texture read what the batch already drew" test became a
    page lookup instead of a walk over every range for every shape;
  - the setup list of a batch remembers the index of every setup, so a repeated
    setup no longer costs a 40-word comparison per shape;
  - a triangle outside the scissor is dropped inside its set-up, before its
    record and the attributes of its three corners are built (nearly half of
    the 113,000 shapes of a four-viewport frame);
  - the shape record is not cleared for triangles, whose set-up writes every
    word, and `texel_rect` reads the common fixed-point case out of the words
    themselves.
- **The whole engine source is in the repository** (`engine/`), with the build
  and the packaging scripts, so a clone can build, change and fix everything.
- **Drawing-thread tooling** for anyone measuring the same things:
  `PS2_PROFILE_WINDOW=<file>` samples the drawing thread and
  `PS2_DRAW_TIME=1` splits `gpu::draw` by part.
- **Documentation for the next person**, or the next assistant: `AGENTS.md`
  carries the state, the measurements and the traps; `docs/HISTORY.md` has the
  history, `docs/TESTING.md` the tests and the measured numbers.

---

## Where this is going

This port is the proof that the approach works: a PS2 game, recompiled to
native x64, running on a PC with no emulator and no per-opcode emulation. The
next step is a second port, in a new repository, built from the start with the
lessons of this one:

- **performance first**: the four-player split screen is the benchmark, and the
  goal is a locked 60 fps there on modest hardware, with the drawing work spread
  over the cores instead of sitting on one thread;
- **mods**: replacing models, textures, music and rules without patching the
  executable;
- **online play**, if the first two work out.

This repository stays as the reference for the game itself: the translation, the
widescreen support, the multitap, the built-in menu snapshot and the cutscene
handling. Fixes that belong to the engine go back upstream, see
[Contributing](#contributing).

---

## Quick start

1. **Download** the package from the [Releases](https://github.com/paralhama/crash-nitro-kart-pc/releases) page (or clone this repository).
2. **Extract** the ZIP anywhere you like.
3. **Place your own game image** inside the `PUT_ISO_HERE` folder:

   ```
   PUT_ISO_HERE\Crash Nitro Kart.iso
   ```

   The formats `.iso`, `.bin` and `.img` are supported. If you already use PCSX2, you can reuse the same image.

4. **Double-click `CrashNitroKart.exe`.**

   Alternatively, run `play.bat`: it starts the game and shows its messages in a console window, which is helpful when something goes wrong.

There is no installation step and no long first run. The first time you enter some tracks you may see a short black screen - see [Troubleshooting](#troubleshooting).

---

## Requirements

| Item | Requirement |
| --- | --- |
| Operating system | Windows 10 or 11, 64-bit |
| Graphics | A GPU with **Vulkan** or **Direct3D 12** support |
| Processor | Any x64 CPU (the release build does **not** require AVX2) |
| Game image | Your own legal copy of Crash Nitro Kart (`SLUS-20649`) as `.iso`, `.bin` or `.img` |

**Tested configuration:** 60 fps on a laptop with an Intel Core i7-9750H (6
cores, 12 threads), 32 GB of RAM and an NVIDIA GeForce RTX 2060, Windows 11,
Direct3D 12. On the same machine a **four-player split-screen race runs at
55-59 fps** (the four-viewport race is the heaviest scene the port has; see
`docs/HISTORY.md`, v1.6).

---

## Controls and hotkeys

The game reads whatever Windows reports as **controller port 0**:

- A **real Xbox controller** works with no extra setup.
- A generic controller also works when Windows sees it as an Xbox controller, including virtual/emulated Xbox pads created by controller-mapping software. No additional driver is needed.
- With no controller connected, the keyboard is player 1 and the Controllers page shows `Keyboard` on line 1. A single controller is always placed on port 1, so it is player 1.

### Gameplay

| Keyboard | Controller | Action |
| --- | --- | --- |
| `W` `A` `S` `D` | Left stick / D-pad | Steer |
| `Space` / `E` / `Q` / `F` / `Shift` | Face and shoulder buttons | Accelerate, brake, hop / drift, use items |
| `Esc` | `Start` | Pause |

Press `F1` at any time to open the [quick menu](#quick-menu); its **Controllers** page tests your pad and remaps keys.

### Hotkeys

| Key | Action |
| --- | --- |
| `F1` | Open the quick menu (also `Select` + `Start` on a controller) |
| `F2` | Change the image filter |
| `F5` | Quick save |
| `F8` | Quick load |
| `F11` | Toggle fullscreen |

The window opens at 88% of your screen height in 16:9. Press `F11` for fullscreen.

---

## Multiplayer

Up to **4 players** at the same time, with no setting. The runtime emulates
Sony's **multitap** on controller port 1, so all four PS2 controller ports the
game expects are there; the pads are players 1 to 4 in the order Windows
reports them, and the keyboard is player 1 when no pad is connected.

To start a four-player race: `MULTIPLAYER` -> `RACE MODE` -> `SINGLE RACE` ->
track, then press `START` on each controller on the "PRESS START BUTTON TO
JOIN!" screen (one at a time is easier) and `START GAME!!!`.

A four-player split screen is the heaviest thing this port draws: it runs at
55-59 fps on the tested machine instead of the 60 fps of a single race (see
`docs/HISTORY.md`).

---

## Quick menu

Open it with `F1` or `Select` + `Start` on the controller. The game is paused while the menu is open.

| Entry | What it does |
| --- | --- |
| **Widescreen** | Toggles 16:9 (on by default) |
| **Resolution** | Chooses 1x, 2x, 3x or 4x internal resolution |
| **Intro and cutscenes** | `off` (default, straight to the menu) or `on` (plays the intro and cutscenes at the next start) |
| **On-screen info** | `off`, `fps` or `detailed` (fps, CPU, GPU, memory and audio) |
| **Controllers: test and change keys** | The pad picture with a filled purple mark on every button that has a key, and a red X when it has none. Left-click a mark (or press `Enter` on a line) to map it; right-click to unmap it. Pad buttons, triggers and stick directions are keys too, and a pad button can share an action with a keyboard key. Buttons the pad is pressing turn green, and the line of the pad being pressed gets a green frame. Every controller Windows lists in `joy.cpl` is shown, including a plain USB joystick; with no controller, line 1 reads `Keyboard`. |

On the Controllers page, **Clear all keys** and **Put back the default keys** sit below the picture. Click a controller line (1-4) or press `TAB` to choose which one the picture follows. If a button you assign already belongs to another action, it is taken from that action: the old action keeps its other keys, and shows a red X when it has none, so a repeated button is easy to spot.

Your choices (widescreen, resolution, cutscenes, on-screen info and key mappings) are stored in `keys.ini`.

---

## Saving your progress

The game saves to a virtual memory card exactly as on the original console. The file `CrashNitroKart.ps2` is created next to the executable. Back it up if you want to keep your progress.

On a first start (no save on the card) the port loads a menu snapshot that is built into the executable, so the game opens at the main menu right away. Once a save exists, the game boots normally and the save opens the menu by itself.

If the game shows **"NO SAVE FILE PRESENT"**:

- Choose **CONTINUE WITHOUT SAVE** with the D-pad and confirm to play without saving.
- Choose **YES** to create a new save.

`F5` / `F8` provide quick save and quick load on top of the regular in-game saving.

---

## Intro and cutscenes

The `.sfd` videos - the intro and the track cutscenes - **play**; the Sofdec/CRI player was fixed upstream in [ps2-native-recomp#207](https://github.com/exoteric33/ps2-native-recomp/pull/207).

By default, the intro and cutscenes are **off**: the port hides their files, the game takes its own "could not play" path and, on a first start, opens at the main menu immediately. This keeps the start fast and avoids replaying the long intro every time.

To watch them, open the quick menu (`F1`), set **Intro and cutscenes** to `on` and start the game again. The next start boots normally, plays the intro and shows the cutscenes in-game. The choice is stored in `keys.ini` (`cutscenes = on` / `cutscenes = off`; older files call the line `movies`).

When a save is already on the memory card the game boots normally either way, and the save opens the menu.

---

## Troubleshooting

| Problem | Cause and solution |
| --- | --- |
| **"No disc image found"** | The ISO is not inside `PUT_ISO_HERE`, or its extension is not `.iso`, `.bin` or `.img`. |
| **Black screen for a few seconds when entering a new track** | Normal. The port is translating a piece of code it had not seen yet. The result is cached, so it will not repeat. |
| **The game closes or shows an error** | Run `play.bat` and read the console output. A log is also written to the `logs\` folder. |
| **Stuck on "NO SAVE FILE PRESENT"** | Use the D-pad to select *CONTINUE WITHOUT SAVE* (or *YES* to create a save) and confirm. |
| **Very high fps on loading screens** | Expected. Static screens (loading) run unthrottled to load faster; gameplay returns to 60 fps. |
| **Controller not detected** | Make sure Windows sees it as an Xbox controller (use controller-mapping software for other pads), then check it in the quick menu's Controllers page. |

If the problem persists, please open an [issue](https://github.com/paralhama/crash-nitro-kart-pc/issues) and attach the log from `logs\`.

---

## How it works

The port uses a recompilation pipeline with three layers:

1. **Recompiler** - reads the game's PS2 executable (`SLUS_206.49`) from *your* ISO and generates equivalent C++, which is compiled to native x64. Code paths not covered by the static pass are compiled on first use (the short black screen). This generated code is derived from the game and is **not** stored in this repository.
2. **Runtime** - reimplements the PS2 hardware the game talks to: the GS (graphics), SPU (audio), IOP (disc, pad and memory card modules), DMA, timers and the kernel.
3. **Host** - the Windows side: window, input, quick menu, key mapping, memory card and logs.

This port only modifies the host and the runtime. The game logic is still the original code, translated from the disc image you own.

### Performance details

- **Fast boot:** with cutscenes off and no save, the built-in menu snapshot opens the menu at once; with cutscenes on, the intro plays at 60 fps. Static screens still run unthrottled.
- **Fast load:** in testing, the 60 fps limiter was the bottleneck, not the disc. When the same picture is shown for 8 refreshes, the runtime stops throttling. Measured on the tested machine: about 405 fps on `LOADING...`, and about 59.2-59.4 fps during races.

---

## Repository layout

| Path | Description |
| --- | --- |
| `CrashNitroKart.exe` | The native game executable |
| `play.bat` | Launcher that shows console messages |
| `dxcompiler.dll`, `dxil.dll` | DirectX shader compiler libraries required by the Direct3D 12 backend |
| `controller.bmp` | Controller image used by the quick menu's Controllers page |
| `PUT_ISO_HERE/` | Put your game image here |
| `engine/` | The full engine source: recompiler, runtime and Windows host |
| `tools/` | `build.ps1`, `publish.ps1` and the translation-time patch |
| `BUILD.md` | How to build the executable and the player package from source |
| `patches/` | The port changes as a diff against the engine base (`cnk-port.patch`) |
| `docs/` | Project history, testing notes and roadmap |
| `AGENTS.md` | Entry point for anyone (or any AI assistant) continuing the project |
| `DEVELOPMENT.md` | Architecture, build instructions, environment variables and design decisions |
| `README.txt` | Short player-oriented instructions included in the release package |

---

## For developers

This repository is the **Crash Nitro Kart port**, and it carries the engine source as well: `engine/` is [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) (MIT) at commit `f61f47f` with the port commits on top. Nothing is missing to build, change or fix the project from a fresh clone, except the game image you have to own.

Useful documents:

- [`BUILD.md`](BUILD.md) - build the executable and the player package from a fresh clone
- [`DEVELOPMENT.md`](DEVELOPMENT.md) - architecture, build steps, environment variables and decisions
- [`AGENTS.md`](AGENTS.md) - where to start when continuing the project
- [`docs/HISTORY.md`](docs/HISTORY.md) - what was done in each phase
- [`docs/TESTING.md`](docs/TESTING.md) - how to test, plus measured results
- [`docs/ROADMAP.md`](docs/ROADMAP.md) - pending work

### Building from source

Everything needed is in the repository; you only bring your own ISO:

```powershell
# dependencies, translation and the runner
powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 -Iso "C:\path\Crash Nitro Kart.iso"

# the player package in dist\Crash Nitro Kart
powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -Zip
```

Requirements, the step-by-step and the release build (built-in menu state, no AVX2) are in [`BUILD.md`](BUILD.md). The engine is built with CMake and Ninja from Visual Studio Build Tools, using the `bash` that ships with Git for Windows.

`patches/cnk-port.patch` is kept for reference: it is the diff between the port and the engine base `4a9953e`, useful to see exactly what changed or to work on top of a clean upstream checkout.

### Developer environment variables

| Variable | Effect |
| --- | --- |
| `PS2_FAST_BOOT=<frame>` | Forces fast boot up to that frame (testing) |
| `PS2_SKIP_CUTSCENES=1` | Hides the `.sfd` intro and cutscenes (the `cutscenes = off` path; `PS2_SKIP_MOVIES` still works) |
| `PS2_BOOT_STATE=1` | Headless run: loads the built-in menu state (testing) |
| `PS2_AUTOSTART=0` | Disables the automatic boot button presses |
| `PS2_FRAME_LOG=<file>` | Writes the wall time of every frame to a file |
| `PS2_NO_LIMIT` | Removes the fps cap (development only) |
| `PS2_GPU_BACKEND=vulkan\|dx12` | Selects the graphics backend |
| `PS2_DX12_COMPILER=fxc\|dxc` | Selects the shader compiler |

---

## Contributing

Fixes and measurements that are about the engine rather than about this game
belong upstream, and are welcome there:

- [**ps2-native-recomp**](https://github.com/exoteric33/ps2-native-recomp) -
  the recompiler and the runtime this port uses (MIT). The speed work of v1.6
  (the shape set-up, the tile helper thread, the batch tests) is written to be
  sent back here, not to fork the engine further.
- [**ps2-web-recomp**](https://github.com/snuri00/ps2-web-recomp) - the web
  port the engine grew from.

For this port itself, open an [issue](https://github.com/paralhama/crash-nitro-kart-pc/issues)
with the log from `logs\` and, when it is a picture problem, a screenshot of
what you see. Please say which graphics backend the quick menu shows
(Vulkan or Direct3D 12) and whether the problem also happens with the other
one.

---

## Credits

- [**ps2-native-recomp**](https://github.com/exoteric33/ps2-native-recomp) by **exoteric33** - the recompiler and runtime that make this port possible.
- [**ps2-web-recomp**](https://github.com/snuri00/ps2-web-recomp) by **Samir Nuri** - the base on which the engine was built.

---

## Legal notice

This project **does not distribute, host or encourage the distribution** of copyrighted material. The executable is a recompilation of the game's code made for preservation and interoperability, and it **only works together with a legitimate copy of the game that you own**.

No game file is uploaded, downloaded or shared by this repository.

*Crash Nitro Kart* is a trademark of **Activision**. *PlayStation 2* is a trademark of **Sony Interactive Entertainment**. This project is not affiliated with either company.

See [`LICENSE`](LICENSE) for the license terms.
