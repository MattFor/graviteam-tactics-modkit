# Graviteam Tactics Modkit

[![CI](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-modkit/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-modkit)](https://github.com/MattFor/graviteam-tactics-modkit/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![|](https://img.shields.io/badge/-6e7681?style=flat)
[![Discord](https://img.shields.io/badge/Discord-5865F2?logo=discord&logoColor=white)](https://discord.gg/T2yNra8A9x)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-FF5E5B?logo=kofi&logoColor=white)](https://ko-fi.com/mattfor)

Mod loader, mod API and tools for Graviteam Tactics: Tunisia 1943, Mius-Front and Steel Armor: Blaze of War.

![Four views of the modkit: a mod in C++, the mods in one battle, the log of the loader, and a table printed by gtdata](docs/images/showcase.png)

## Features

- The loader is one DLL in the game folder. It loads every mod in `modkit/mods` and changes no game file.
- The options of all mods, with their keys, are in one menu in the game. `Insert` opens it.
- A mod that crashes is switched off, and the game goes on.
- The mod API is one C header: engine messages, keys, vehicles, aircraft, soldiers, sights, damage, camera, drawing.
- `gtctl` plays a battle on a hidden display and takes screenshots. Its console reads memory, calls engine functions
  and presses keys.
- `gtdata` unpacks the game's packs and prints its configs. `gtre` decompiles its libraries with Ghidra.

## Requirements

- One of the three games from Steam, on Windows 11 or on Linux with Proton.
- Any build of the game since 21 November 2026. The loader finds its places in a new build
  [by itself](docs/engine.md#game-builds).

## Install

Run this in the game folder (Steam: Manage, Browse local files):

```sh
curl -LO https://github.com/MattFor/graviteam-tactics-modkit/releases/latest/download/graviteam-tactics-modkit.zip
unzip graviteam-tactics-modkit.zip
```

On Windows, extract the zip into the game folder.

Steel Armor needs the zips with `-steel-armor` in the name, for the modkit and for each mod.

On Linux, set the Steam launch options to `WINEDLLOVERRIDES="dinput8,dbghelp,x3daudio1_7=n,b" %command%` for the
first start. The loader saves this setting. Then clear them.

A mod goes in `modkit/mods`, which the loader makes.
The co-op mod gtmf-coop has its own `dinput8.dll`: install only one of the two.

A mod has all the rights of the user who starts the game. Install only trusted mods.

### Mods

- [Direct Control](https://github.com/MattFor/graviteam-tactics-direct-control): steer any vehicle or soldier.
- [Minimap](https://github.com/MattFor/graviteam-tactics-minimap): a small map of the battle.
- [Cheat Menu](https://github.com/MattFor/graviteam-tactics-cheat-menu): no damage, endless ammunition.
- [Performance](https://github.com/MattFor/graviteam-tactics-performance): more pictures per second.
- [Multiplayer](https://github.com/MattFor/graviteam-tactics-multiplayer): online battles.

## Usage

A mod is one DLL that includes [gtmod.h](include/gtmod.h). Build the example and put it in the game folder:

```sh
x86_64-w64-mingw32-g++ -std=c++20 -shared -static -I include -o example.dll mods/example/example.cpp
cp example.dll "$(tools/gtctl path)/modkit/mods/"
```

Then try it in a battle that runs without a window (Linux):

```sh
tools/gtctl run                    # start the last saved battle, hidden and silent
tools/gtctl cmd help               # all commands
tools/gtctl cmd objects i_techn    # list the vehicles
tools/gtctl shot battle.png        # screenshot
tools/gtctl stop
```

More: [writing a mod](docs/writing-a-mod.md), [the console](docs/console.md), [the engine](docs/engine.md).

## Building

With CMake and MinGW-w64. For Steel Armor: preset `mingw32`, folder `build32`.

```sh
cmake --preset mingw && cmake --build --preset mingw
cmake --install build --prefix "$(tools/gtctl path)"    # into the game folder
```

## Removal

Delete `dinput8.dll`, `dbghelp.dll` (Steel Armor: `x3daudio1_7.dll`) and the `modkit` folder from the game folder.

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).

This project is not affiliated with [Graviteam](https://graviteam.com/). It holds no game files.
