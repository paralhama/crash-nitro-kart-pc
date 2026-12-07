# Building Crash Nitro Kart for PC from source

This repository carries everything needed to build, change and fix the port:

| Path | What it is |
| --- | --- |
| `engine/` | The full engine source: the PS2 recompiler, the runtime (GS, SPU, IOP) and the Windows host (window, input, quick menu, key mapping) |
| `tools/build.ps1` | Translates the game from your ISO and builds the runner |
| `tools/publish.ps1` | Assembles the player package (executable, DLLs, `play.bat`, `README.txt`, `PUT_ISO_HERE/`) |
| `tools/cnk-skip-movies.pnach` | Opt-in translation-time patch that forces the game's "did not play" path for every `.sfd`; kept only to reproduce the old packages, a normal build leaves it out |
| `patches/cnk-port.patch` | The port changes as a diff against the engine base `4a9953e`, for reference |
| `CrashNitroKart.exe` | A ready build, so players do not have to build anything |

You need **your own copy of the game** (PlayStation 2, `SLUS-20649`). No game
file is in this repository, and none is ever committed: the build writes what
it extracts into `engine/games/` and `engine/generated/`, and git ignores both.

## Requirements

- Windows 10 or 11, 64-bit
- [Git for Windows](https://git-scm.com) (provides `bash`) and Python 3 on `PATH`
- Visual Studio 2022 Build Tools with **Desktop development with C++**
  (provides CMake and Ninja)
- About 15 GB of free disk space (translation output, build and dependencies)
- Your game disc image (`.iso`, `.bin`, `.cue`, `.chd`, `.zip` or `.7z`)

The dependencies the engine needs (llvm-mingw, SDL2, wgpu-native, DXC) are
downloaded by `engine/scripts/setup.sh`; they are not in the repository.

## Build

```powershell
# 1. Dependencies, translation and the runner (first time)
powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 `
    -Iso "C:\path\Crash Nitro Kart.iso"

# 2. Assemble the package in dist\Crash Nitro Kart
powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -Zip
```

The first call downloads the dependencies and explores the game to find code
the static pass missed, so it takes a while. After the game has been
translated, rebuilding a change to the port is much faster:

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 `
    -Iso "C:\path\Crash Nitro Kart.iso" -SkipSetup -NoExplore
```

`publish.ps1` writes `dist\Crash Nitro Kart\` and, with `-Zip`, a
`dist\CrashNitroKart-PC.zip` next to it. To test the executable without the
package, run `engine\build\pack-cnk\ps2run.exe`; put the ISO in a
`PUT_ISO_HERE` folder beside it (or in `dist\Crash Nitro Kart\PUT_ISO_HERE`).

### Cutting a release build

A release must run on any x64 PC, so AVX2 stays off (the scripts do that by
default; `-KeepAvx2` builds for your machine only). The ready-to-play
executable also carries the built-in menu state, a snapshot embedded as a
trailer (`tools/embed_boot_state.py`). Reproducing the published build:

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 `
    -BootState "C:\path\boot_state.z" -Zip
```

`boot_state.z` and `boot_state.size` are not in the repository: the state is
taken from a run of the game, so it is guest data. Without `-BootState` the
port builds and plays normally, it just boots through the intro instead of
opening at the menu on a first start.

Do **not** add `-FilmPatch` to a normal build. That switch applies the
translation-time form of a change that makes the game's film player report
"did not play" every time: the intro and the cutscenes stay silent even with
`cutscenes = on`. The same change is also in the engine as a boot patch
(`engine/runtime/include/ps2/bootpatch.hpp`, applied at every start with
`[patch] SLUS-20649: ...` in the log), and that is what silenced the films in
the 1.0-1.4 packages. The port now turns the boot patches off whenever
`cutscenes = on`, so the films play; the `off` default was never affected,
because the runtime hides the `.sfd` files and the game takes that path by
itself.

### How the start behaves

- `cutscenes = off` (default): the `.sfd` files are hidden, the game takes its
  own "could not play" path, and with no save the built-in menu state opens the
  main menu at once (single player, multiplayer, options).
- `cutscenes = on`: the films are visible, the boot runs at the TV's rate and
  the intro plays; cutscenes play in-game too.
- Loads, in either mode: a picture that stays on screen for 8 refreshes runs
  unthrottled, and the frame the picture changes on is already back at 60 fps
  (the sound made during the load is dropped instead of being played out).

## Changing the port

Everything is editable in place:

- game-specific behaviour lives in `engine/host/` (window, input, quick menu,
  key mapping, memory card) and `engine/runtime/` (the emulated PS2 hardware);
- it is C++20, built by CMake and Ninja; the translation itself is in
  `engine/recomp/`;
- after any change, run `build.ps1` again (with `-NoExplore` once the game has
  been translated) and then `publish.ps1`.

There is no game-specific code anywhere: the same engine runs 50+ other games.
A fix in `engine/` should therefore stay general unless it really is about this
game.

### Updating from the upstream engine

`engine/` is a vendored copy of
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp)
(MIT, by Samir Nuri) at commit `f61f47f`, with the port commits on top. To take
new upstream work:

```bash
git subtree pull --prefix=engine https://github.com/exoteric33/ps2-native-recomp.git main
```

The conflicts, if any, are in the files the port touches: `host/`,
`runtime/` and `CMakeLists.txt`.

## What is never committed

- game images (`*.iso`, `*.bin`, `*.chd`, ...) and anything extracted from
  them (`SLUS_*`, `SYSTEM.CNF`, `engine/games/`, `engine/generated/`);
- build output and downloaded dependencies (`engine/build/`,
  `engine/third_party/`, `dist/`);
- logs, screenshots, memory cards and save states.
