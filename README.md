# Crash Nitro Kart — Native PC Port

Native recompilation of **Crash Nitro Kart** (PlayStation 2, `SLUS-20649`) for
Windows, built with the
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) engine.

It is not an emulator. The game's ELF is translated to C++ and compiled to native
x64 code, which runs directly on your PC.

**This repository does not contain any game files.** You need your own copy of
the disc.

---

## How to play

1. **Download the package** from [Releases](../../releases) (or clone the repository).
2. **Extract** the ZIP anywhere.
3. Put **your own ISO** inside `PUT_ISO_HERE`:

   ```
   PUT_ISO_HERE\Crash Nitro Kart.iso
   ```

   `.iso`, `.bin` and `.img` are supported. If you already use PCSX2, you can use
   the same image.

4. **Double-click `CrashNitroKart.exe`.**

   (`play.bat` does the same and shows the messages in a console window, which
   helps when something goes wrong.)

The port reads the image directly from the file: nothing is copied, extracted or
sent anywhere. There is no "installation" and no long first run.

---

## Controls

| Keyboard | Controller | Action |
|---|---|---|
| `W` `A` `S` `D` | left stick / D-pad | steer |
| `Space` / `E` / `Q` / `F` / `Shift` | buttons | accelerate, brake, items |
| `Esc` | `Start` | pause |
| `F1` | — | show the commands on screen |

The game reads whatever Windows reports as controller port 0:

- A **real Xbox controller** works out of the box.
- A generic controller also works when Windows sees it as an Xbox controller —
  including virtual/emulated Xbox pads created by controller-mapping software.
  No extra driver is needed beyond what Windows already exposes to the game.

| Key | Action |
|---|---|
| `F5` | quick save |
| `F8` | quick load |
| `F11` | full screen |
| `F2` | picture style |

### Quick menu

`Select + Start` on the controller (or `F1`) opens the quick menu and pauses the
game:

| Entry | What it does |
|---|---|
| **Widescreen** | toggles 16:9 (on by default) |
| **Resolution** | 1x, 2x, 3x (1080p) or 4x |
| **On-screen info** | `off`, `fps` or `detailed` |
| **Show keys** | lists the commands |
| **Controllers: test and change keys** | tests the pad and remaps keys |

The window opens at 88% of the screen height in 16:9. `F11` switches to full
screen.

The game also saves to a memory card normally: `CrashNitroKart.ps2` is created
next to the executable.

---

## Requirements

- Windows 10 or 11, 64-bit
- A video card with **Vulkan** or **Direct3D 12**
- An x64 processor (the release build does not require AVX2)

Tested at 60 fps on a laptop with a Core i7-9750H and a GeForce RTX 2060.

---

## Known limitation: movies are skipped

The `.sfd` videos (intro, openings and track cutscenes) **do not play**.

The game's Sofdec/CRI video player is not complete in the runtime used by this
port: it decodes a few frames, fills the buffer and waits for a clock that never
arrives — the black screen stays forever.

So the port makes the player answer "could not play", which is a path the game
itself already has for an unreadable movie. The game moves on and opens directly
at the menu.

Everything else works: menus, character and track select, racing, HUD, minimap
and sound.

This is reported in
[exoteric33/ps2-native-recomp#199](https://github.com/exoteric33/ps2-native-recomp/issues/199).
When the player is fixed upstream, the movies will play again.

---

## Common problems

**"No disc image found"**
The ISO is not in `PUT_ISO_HERE`, or the extension is not `.iso` / `.bin` / `.img`.

**The screen stays black for a few seconds when entering a new track**
This is normal: the port is translating a piece of code it did not know yet. It
caches the result and does not repeat it.

**It closes or shows an error**
Run `play.bat` and read the message in the console window. The log is also
written to `logs\`.

**Stuck on "NO SAVE FILE PRESENT"**
Use the D-pad to choose *CONTINUE WITHOUT SAVE* and confirm. To create a save,
choose *YES*.

---

## For developers

This repository is the **Crash Nitro Kart port**. The
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) engine is a
dependency/credit, not the project itself.

- [`AGENTS.md`](AGENTS.md) — entry point for anyone (or an AI) continuing the project.
- [`DEVELOPMENT.md`](DEVELOPMENT.md) — architecture, build, variables and decisions.
- [`docs/HISTORY.md`](docs/HISTORY.md) — what was done in each phase.
- [`docs/TESTING.md`](docs/TESTING.md) — how to test and measured results.
- [`docs/ROADMAP.md`](docs/ROADMAP.md) — pending work.
- `patches/cnk-port.patch` — all port changes on top of base `4a9953e`.

Build:

```sh
git clone https://github.com/exoteric33/ps2-native-recomp.git
cd ps2-native-recomp
git checkout 4a9953e
git apply /path/to/repo/patches/cnk-port.patch
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only \
     --pnach /path/to/repo/patches/cnk-skip-movies.pnach
bash scripts/pack_runner.sh cnk      # static exe, one file
```

Important: **`--patches` at runtime does not work for this**. An in-memory patch
does not affect code already translated; it must go through `--pnach`, which is
applied to the ELF **before** translation.

---

## Credits

- [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) — by
  **exoteric33**: the recompiler and runtime that make this possible.
- [ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp) — by **Samir Nuri**,
  the base the engine was built on.
- [cnk-decomp](https://github.com/YacaloX-Studios/cnk-decomp) — by
  **YacaloX-Studios**: documentation of the game's asset formats.

---

## Legal notice

This project **does not distribute, host or encourage the distribution** of
copyrighted material. The executable is a recompilation of the game's code made
for preservation and interoperability, and **only works together with a
legitimate copy of the game that you own**.

No game file is uploaded, downloaded or shared by this repository.

*Crash Nitro Kart* is a trademark of **Activision**. *PlayStation 2* is a
trademark of **Sony Interactive Entertainment**. This project is not affiliated
with either company.
