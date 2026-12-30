# Whalefall

**An unofficial port of Xenoblade Chronicles X: Definitive Edition to Linux, built from your own copy of the game.**

> **Made with [Meridian](https://github.com/DuIslingr/Meridian)**, the base all four ports share: it takes the place of the console's system and graphics.
> The other ports: [Swordfall](https://github.com/DuIslingr/Swordfall) (Xenoblade Chronicles) · [Skytide](https://github.com/DuIslingr/Skytide) (2) · [Tenfold](https://github.com/DuIslingr/Tenfold) (3).

Whalefall translates the program in your own dump of the Switch 2 Edition into C++, once, on your computer, and builds it into a native
program: no emulator. [What it adds](#what-it-adds) is below.

> **Work in progress.** It runs on Linux only, and you build it yourself: see [Project status](#project-status).

> **No game files are included.** This repository holds none of the game's program, shaders, pictures, music or text, and no keys. You need your own
> legally obtained copy of Xenoblade Chronicles X. Please don't ask for game files.

## Contents

- [What it adds](#what-it-adds)
- [Project status](#project-status)
- [What you need](#what-you-need)
- [Getting started](#getting-started)
- [Settings](#settings)
- [Controls](#controls)
- [Mods](#mods)
- [Where things are stored](#where-things-are-stored) · [Updating](#updating)
- [Reporting a problem](#reporting-a-problem)
- [For developers](#for-developers)
- [Legal](#legal) · [License](#license) · [Credits](#credits)

## What it adds

- **[Picture](#settings)** - resolutions up to 4K, upscalers (DLSS, FSR 4, FSR 3.1), 16x anisotropic filtering, HDR, vsync and frame limits.
- **High frame rates** - 90 and 120 fps, new and not yet tried in play: the game still thinks 30 times a second, and more pictures are drawn in between, so its speed cannot change. If your computer is too slow for them it draws fewer. Cutscenes and films stay at 60. Pick a limit above 60 to use it.
- **Sharper shadows** - up to 3x the original size.
- **Longer view distance** - characters, enemies and scenery keep their detail up to several times farther away.
- **[Field of view](#settings)** - up to 1.75x as wide while you play; cutscenes keep their own view.
- **[Ultrawide](#settings)** - 21:9 and 32:9, or the shape of your window, with menus that keep their own shape.
- **Effects you can switch off** - depth of field and motion blur.
- **The game's own graphics settings** - a page "Advanced" lists what the game reads from its graphics file, 89 of them changeable, and applies changes while you play.
- **[Controls](#controls)** - keyboard, mouse and controllers, your own bindings, gyro and rumble.
- **[Saves and mods](#mods)** - saves are backed up by themselves; mods are folders laid over the game's files.

Fixed on the way:

- A crash at the start on a busy computer is prevented.
- The picture in a save shows the scene.
- Textures reach their full size sooner, and the menus' pictures load faster.

## Project status

| | Status |
|---|---|
| Linux (x86_64) | The only system it runs on. |
| Windows, macOS | Not supported. |
| Xenoblade Chronicles X, Switch 2 Edition 2.0.0 | The one version it is made for (title 0400453019AA8001, build id `cecd4049...`). `build.sh` checks it. The Switch 1 version does not work. |
| Playing | Runs on Meridian at a steady 60 fps, with sound and music. The pictures in saves were too dark; the fix is in, but not yet confirmed in play. |
| AMD graphics cards | Tested on a Radeon RX 7900 with Mesa's driver. |
| NVIDIA and Intel | **Not tested with this version.** Reports are very welcome. |
| Field of view, ultrawide, shadows, "Advanced" page, rates above 60 | New: built and checked, not yet tried in play. |
| Downloads | [Releases](https://github.com/DuIslingr/Whalefall/releases), for Linux. A release never holds a finished game, as that contains its program in translated form: it holds the port's own files, and builds the game on your computer from your copy. |
| [RecompLauncher](#with-recomplauncher) | Prepared for it. Not tried inside the launcher yet. |

## What you need

- **A PC with Linux (x86_64)** and a graphics card with Vulkan 1.3. 16 GB of memory; with less than 20 GB the build runs fewer jobs at a time.
- **Free disk space:** 15 GB for the game, and about 3 GB for the build.
- **To build:** clang 17 or later and lld, CMake 3.25 or later, Ninja, Python 3, git, the .NET 11 SDK and `patch` (for the shaders; a release needs neither),
  and the development files of FFmpeg, Opus, libvpx, dav1d, libvorbis, X11 or Wayland, and PipeWire, PulseAudio or ALSA. `build.sh` names what is missing
  before it starts. `ccache` makes later builds faster.
- **Your own copy of Xenoblade Chronicles X, Switch 2 Edition, updated to 2.0.0**, dumped from your own console with your own tools. Either a `.nup` file, or
  extracted, decrypted folders in `dump/`:
  - `exefs/` - the program (`main`, `sdk`, `rtld`, `subsdk0`);
  - `romfs/` - the game's data.

  How to dump the game is not covered here. Nothing here decrypts anything or needs keys; an encrypted package (`.nsp`, `.xci`) is not accepted.

## Getting started

1. Get this repository, with Meridian inside it at the version it was made with:

   ```bash
   git clone --recurse-submodules https://github.com/DuIslingr/Whalefall.git && cd Whalefall
   ```
2. Install the Python packages of the translator:

   ```bash
   python3 -m venv .venv && .venv/bin/pip install -r meridian/recomp/requirements.txt
   ```
3. Build it from your copy of the game. Leave the file name out if `dump/` is already filled:

   ```bash
   ./build.sh "/path/to/your game.nup"
   ```

   This unpacks the game, translates and compiles its program, and converts its shaders (about 20,300). If something is missing, it says what.
4. Play:

   ```bash
   ./play.sh
   ```

### With RecompLauncher

[RecompLauncher](https://recomplauncher.com) can install a release and do steps 1 to 4 for you: choose your `.nup` file or your folder, and it builds the game and
shows how far it is. The tools of [What you need](#what-you-need) still have to be on your computer; the setup names the ones that are missing. Everything
it makes is then in the folder `recompdata` of the game. Without the launcher, a release works the same way:

```bash
./whalefall --prepare --game="/path/to/your game.nup" && ./whalefall
```

> The port is built from **your** copy on **your** computer. Never share `dump/`, `build/`, `run/shader_cache/` or `recompdata/`, or a build that
> contains them: that is the game's copyrighted content.

## Settings

**Esc**, or **−** and **+** together on a controller, opens the settings menu over the game. Most changes apply at once; the menu says where a
restart is needed.

| Setting | Choices |
|---|---|
| Upscaler | DLSS, FSR 4, FSR 3.1 or off, with quality modes and sharpness. FSR 4 and DLSS need files of their makers: [Meridian's page on upscalers](https://github.com/DuIslingr/Meridian/blob/main/docs/UPSCALERS.md) |
| Frame limit | Automatic (60 fps), or a limit of your own up to 120 |
| Shadow resolution | the original, or up to 3x. More memory, also on the graphics card: little, as this game's shadow maps are small. From the next start on |
| View and detail distance | the original, or longer by a factor. Costs graphics card and processor time |
| Field of view | the original, or 1.1x to 1.75x as wide. Characters get smaller, and more is drawn |
| Picture shape | 16:9, the shape of the window, 21:9 or 32:9. Menus and the HUD stay in a 16:9 area in the middle, films stay 16:9. Full-screen artwork may be stretched to the sides. A wider picture has no more detail across than before, so raise the output resolution with it |
| Effects | depth of field, motion blur: on or off |
| HDR | off, on or automatic, with the brightness of your screen |
| Advanced | the game's own graphics settings, by group, with a search. They are kept in `run/graphics_config/changes.txt`, which you can also edit while the game runs |
| Controls, sound, language | bindings, mouse and stick speed, gyro, rumble, volume, the game's language |

Everything else is in `run/nxrt.ini`; Meridian's [list of settings](https://github.com/DuIslingr/Meridian/blob/main/runtime/docs/CONFIG.md) explains it.

## Controls

Controllers work through SDL: Xbox, PlayStation, Nintendo and others.

| Switch button | Key | Switch button | Key |
|---|---|---|---|
| A / B | Space or Enter / Backspace | Left stick | W A S D or arrow keys |
| X / Y | U / O | Right stick (camera) | I J K L |
| L / R | Q / E | Stick clicks | Shift / Ctrl |
| ZL / ZR | 1 / 2 | + / − | Tab or `=` / `-` |

**Mouse:** The left button is A, the right button is B, and the wheel moves through lists.

| Key | What it does |
|---|---|
| Esc | settings menu |
| F10 | frames per second |
| F11 or Alt+Enter | full screen |
| F12 | saves a picture to `run/shots_manual/` |

## Mods

Put each mod in a folder of its own, `run/mods/<name>/romfs/`, with its files laid out as in the game. A mod can also replace single bytes of an archive:
`run/mods/<name>/.ard/<archive>/<offset>.bin`. Order and switched-off mods are in `[mods]` of `run/nxrt.ini`. Mods with program patches for the console or
for emulators do not work.

## Where things are stored

| Folder | What is in it |
|---|---|
| `dump/` | your copy of the game; only read |
| `build/` | the translated program and the port |
| `run/save/`, `run/save_backups/` | your saves, and copies of them: the last 10 and one for each of the last 7 days |
| `run/nxrt.ini`, `run/controls.ini` | your settings, copied from `defaults/` at the first start |
| `run/mods/` | mods |
| `run/shader_cache/` | the converted shaders |
| `run/xcx_boot.log` | the log of the last run |

git ignores all of them, so nothing of the game can be committed by accident. Under RecompLauncher they are in `recompdata/`.

## Updating

```bash
git pull && git submodule update --init && ./build.sh
```

Only what changed is made anew. Your saves and settings stay.

## Reporting a problem

Open an issue with `run/xcx_boot.log`, your system, your graphics card and driver, and what you did. **Never attach files of the game**, translated
code, converted shaders or a build.

MangoHud is switched off for the game because its Vulkan layer crashes it. `XCX_MANGOHUD=1 ./play.sh` tries it anyway.

## For developers

| Path | What is in it |
|---|---|
| `src/` | the port's own code: start-up, fixes, settings. Each file says what it changes in the game and where |
| `sites/` | the addresses in the game's program at which the port's code runs |
| `lift/config.py` | facts the translator needs about this version of the game |
| `scripts/` | the steps of `build.sh`: `lift.sh` translates, `compile.sh` compiles, `link.sh` builds, `shaders.sh` converts the shaders |
| `defaults/` | the settings a new install starts with |
| `meridian/` | [Meridian](https://github.com/DuIslingr/Meridian), at the commit this version is made with (a git submodule) |
| `whalefall`, `recomplauncher.json` | the program and the description of a release; `meridian/tools/port/package.sh <version>` packs one |

To work on Meridian at the same time, point `MERIDIAN_DIR` at your own checkout. What is useful to more than one game belongs there.

## Legal

This is an independent, unofficial project. It is not affiliated with, endorsed by or sponsored by Nintendo, Monolith Soft, NVIDIA or AMD. *Xenoblade
Chronicles* and all other names are trademarks of their owners and are used only to say what the software works with.

The repository contains no game program, translated or not, no game assets and no converted shaders, and nothing in it goes around a copy
protection. You are responsible for owning the game and for following the laws of your country.

## License

[GPL-3.0-or-later](LICENSE). Parts under other licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The licence covers this
repository's own code, not the game, and not what the build makes from it.

## Credits

Most of this was made by others first: leitoga's **XCX-PC-PORT**, weile10000's **xc2-ns2-recomp**, and the projects behind them.
[CREDITS.md](CREDITS.md) names them.

Much of the work on this repository was done with an AI assistant; those commits say so.
