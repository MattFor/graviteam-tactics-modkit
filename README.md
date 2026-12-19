# Graviteam Tactics Modkit

[![CI](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-modkit)](https://github.com/MattFor/graviteam-tactics-modkit/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Mod loader and tools for Graviteam Tactics: Tunisia 1943, with a mod that lets you drive and fight a tank yourself.

![A Sherman that the player drives with W A S D fires its gun; the camera follows from behind.](docs/images/direct-control.png)

## Features

- The Direct Control mod puts you in a tank. Select it, press `\`, then drive with W A S D and aim with the mouse.
  The crew keeps loading the gun.
- The loader is one DLL in the game folder. It loads every mod in `modkit/mods` and changes no game file.
- The mod API is one C header: find engine objects, hook their messages, read keys, drive vehicles, move the camera.
- A console reads and writes memory, calls engine functions and presses keys in the running game, from a shell.
- `gtctl` plays a battle on a hidden display, so a test needs no window. It sends commands and takes screenshots.
- `gtdata` unpacks the game's packs and prints its compiled configs. `gtre` decompiles its libraries with Ghidra.

## Requirements

- Graviteam Tactics: Tunisia 1943 from Steam, on Windows or on Linux with Proton.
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

In a battle, select a tank and press `\`:

| Key                | Action                                |
|--------------------|---------------------------------------|
| `\`                | Take the selected tank, or release it |
| `W` `S`            | Forward, reverse                      |
| `A` `D`            | Turn                                  |
| `Space`            | Brake                                 |
| Mouse              | Aim the turret and the gun            |
| Left mouse button  | Fire the main gun                     |
| Right mouse button | Fire the coaxial machine gun          |

To write a mod, start with the console in a battle that runs without a window (Linux):

```sh
tools/gtctl run                         # start the battle you saved last, hidden and silent
tools/gtctl cmd objects i_techn         # list the vehicles
tools/gtctl cmd direct-control state    # position, speed, gear, turret and gun of the selected one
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
