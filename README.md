# Graviteam Tactics Modkit

[![CI](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-modkit)](https://github.com/MattFor/graviteam-tactics-modkit/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Mod loader and tools for Graviteam Tactics: Tunisia 1943, with a mod that lets you fight as one tank or one soldier.

![A Sherman that the player drives with W A S D fires its gun; the camera follows from behind.](docs/images/direct-control.png)

## Features

- The Direct Control mod gives you a tank or a soldier. Select one, press `\`, then move with W A S D and aim with
  the mouse. A tank's crew keeps loading the gun, and the gunner allows for the drop of the shell.
- The loader is one DLL in the game folder. It loads every mod in `modkit/mods` and changes no game file.
- The mod API is one C header: engine objects and their messages, keys, vehicles, soldiers, the camera, 2D drawing.
- A console reads and writes memory, calls engine functions and presses keys in the running game, from a shell.
- `gtctl` plays a battle on a hidden display, so a test needs no window. It sends commands and takes screenshots.
- `gtdata` unpacks the game's packs and prints its compiled configs. `gtre` decompiles its libraries with Ghidra.

## Requirements

- Graviteam Tactics: Tunisia 1943 from Steam. Tested on Linux with Proton; not tested on Windows yet.
- The game build in [docs/engine.md](docs/engine.md#game-builds). On another build the loader turns itself off and
  says so in `modkit/modkit.log`.

## Install

Run this in the game folder (Steam: Manage, Browse local files):

```sh
curl -LO https://github.com/MattFor/graviteam-tactics-modkit/releases/latest/download/graviteam-tactics-modkit.zip
unzip graviteam-tactics-modkit.zip
```

On Windows, extract the zip into the game folder. Then start the game as usual. If `modkit/modkit.log` does not
appear on Linux, set the Steam launch options to `WINEDLLOVERRIDES="dinput8=n,b" %command%`.

## Usage

In a battle, select a tank or a soldier on foot and press `\`:

| Key                | Action                                        |
|--------------------|-----------------------------------------------|
| `\`                | Take the selected unit, or release it         |
| `W` `A` `S` `D`    | Drive and turn; a soldier goes where you look |
| `Space`            | Brake                                         |
| `Shift`, `C`       | A soldier runs; he lies down or stands up     |
| Mouse              | Aim                                           |
| Left mouse button  | Fire the main gun, or the soldier's weapon    |
| Right mouse button | Fire the coaxial machine gun                  |
| `V`, `R`           | Sight view, zoomed in; the next type of shell |

To write a mod, start with the console in a battle that runs without a window (Linux):

```sh
tools/gtctl run                         # start the battle you saved last, hidden and silent
tools/gtctl cmd objects i_techn         # list the vehicles
tools/gtctl cmd direct-control state    # what the selected one does now
tools/gtctl shot battle.png             # screenshot
tools/gtctl stop
```

More: [Direct Control](docs/direct-control.md), [writing a mod](docs/writing-a-mod.md),
[the console](docs/console.md), [the engine](docs/engine.md).

## Building

It needs CMake and MinGW-w64.

```sh
cmake --preset mingw && cmake --build --preset mingw
cmake --install build --prefix "$(tools/gtctl path)"    # into the game folder
```

## Removal

Delete `dinput8.dll` and the `modkit` folder from the game folder.

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).

This project is not affiliated with Graviteam. It holds no game files.
