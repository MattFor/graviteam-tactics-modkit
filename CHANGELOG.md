# Changelog

## [Unreleased]

### Added

- Mod loader for Graviteam Tactics: Tunisia 1943: a `dinput8.dll` that loads every mod in `modkit/mods`.
- Mod API in one C header: engine objects, message hooks, keys and mouse, vehicles, soldiers, camera, 2D drawing.
- Direct Control mod: drive the selected tank with W A S D, aim with the mouse, fire with the mouse buttons.
  It has a sight view, a choice of shell and an aim mark, and the gunner allows for the drop of the shell.
- Direct Control also moves a soldier on foot: he walks, runs, lies down, aims and fires.
- Console for the running game: read and write memory, call functions, press keys.
- `gtctl`: play a battle without a window, send console commands, take screenshots.
- `gtdata` and `gtre`: read the game's packs and configs, decompile its libraries.
