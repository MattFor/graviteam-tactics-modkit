# Graviteam Tactics Modkit

[![CI](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-modkit)](https://github.com/MattFor/graviteam-tactics-modkit/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Mod loader, mod API and tools for Graviteam Tactics: Tunisia 1943 and Mius-Front.

![Four views of the modkit: the start of a mod in C++, a Sherman that fires because of a console call, the log of the loader and the console, and the ammunition table of the game printed by gtdata](docs/images/showcase.png)

## Features

- The loader is one DLL in the game folder. It loads every mod in `modkit/mods` and changes no game file.
- The options of all mods, with their keys, are in one menu in the game. `Insert` opens it.
- A mod that crashes is switched off, and the game goes on.
- The mod API is one C header: engine messages, keys, vehicles, aircraft, soldiers, sights, damage, camera, drawing.
- On Linux it also prevents a deadlock of Wine at the start of the game.
- A console reads and writes memory, calls engine functions and presses keys in the running game, from a shell.
- `gtctl` plays a battle on a hidden display, sends commands and takes screenshots.
- `gtdata` unpacks the game's packs and prints its configs. `gtre` decompiles its libraries with Ghidra.

## Requirements

- Graviteam Tactics: Tunisia 1943 or Mius-Front from Steam. Tested on Linux with Proton. On Windows the loader starts
  with the game; mods in a battle are not tested there yet.
- The game build in [docs/engine.md](docs/engine.md#game-builds). On another build the loader turns itself off and
  says so in `modkit/modkit.log`.

## Install

Run this in the game folder (Steam: Manage, Browse local files):

```sh
curl -LO https://github.com/MattFor/graviteam-tactics-modkit/releases/latest/download/graviteam-tactics-modkit.zip
unzip graviteam-tactics-modkit.zip
```

On Windows, extract the zip into the game folder and start the game as usual.

On Linux, set the Steam launch options to `WINEDLLOVERRIDES="dinput8,dbghelp=n,b" %command%` for the first start.
The loader then saves this setting for the game. After that, the launch options can be empty again.

A mod goes in `modkit/mods`. The loader makes that folder at the first start.

A mod is a program with all the rights of the user who starts the game. Install only mods from a trusted source.

### Mods

- [Direct Control](https://github.com/MattFor/graviteam-tactics-direct-control): take over any vehicle, gun or soldier.
- [Minimap](https://github.com/MattFor/graviteam-tactics-minimap): the battle from above in a corner.
- [Cheat Menu](https://github.com/MattFor/graviteam-tactics-cheat-menu): no damage, endless ammunition, repairs.
- [Multiplayer](https://github.com/MattFor/graviteam-tactics-multiplayer): battles together or against each other over the internet.

## Usage

A mod is one DLL that includes [gtmod.h](include/gtmod.h). Build the example and put it in the game folder:

```sh
x86_64-w64-mingw32-g++ -std=c++20 -shared -static -I include -o example.dll mods/example/example.cpp
cp example.dll "$(tools/gtctl path)/modkit/mods/"
```

Then try it in a battle that runs without a window (Linux):

```sh
tools/gtctl run                    # start the last saved battle, hidden and silent
tools/gtctl cmd help               # all commands, with those that mods added
tools/gtctl cmd objects i_techn    # list the vehicles
tools/gtctl shot battle.png        # screenshot
tools/gtctl stop
```

More: [writing a mod](docs/writing-a-mod.md), [the console](docs/console.md), [the engine](docs/engine.md).

## Building

It needs CMake and MinGW-w64.

```sh
cmake --preset mingw && cmake --build --preset mingw
cmake --install build --prefix "$(tools/gtctl path)"    # into the game folder
```

## Removal

Delete `dinput8.dll`, `dbghelp.dll` and the `modkit` folder from the game folder.

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).

This project is not affiliated with Graviteam. It holds no game files.
