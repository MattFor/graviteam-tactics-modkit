# Changelog

## [Unreleased]

### Added

- `gtctl sandbox DIR` makes a copy of the game for tests, and `gtctl run --menu` starts such a copy at its menu.
- Two games in different folders can run at the same time under `gtctl`.
- Release files carry a build provenance attestation. Check one with `gh attestation verify FILE -R MattFor/graviteam-tactics-modkit`.

### Fixed

- Linux: the game no longer hangs at its start, or on the way back from a battle to the menu. Wine has a deadlock there, also without mods. The new `dbghelp.dll` prevents it.
- `gtdata unpack` writes only inside the folder you give it, also when a pack holds names such as `..`.
- The console's `read` and `dump` refuse a size that is too large. The game crashed.

## [1.0.2] - 00:18 CET 20-12-2026

### Changed

- This release fits only the new game build. Keep 1.0.1 for Mius-Front until Steam updates it.

### Fixed

- The loader works with the Tunisia 1943 update of 19 December 2026. Since that update, mods did not load.
- `ray_hit` does not stop at a unit the ray starts inside, such as the comrade beside a lying soldier.

## [1.0.1] - 22:56 CET 19-12-2026

### Added

- Graviteam Tactics: Mius-Front. It has the same engine build as Tunisia 1943.
- `gtctl`: `GT_APP=312980` drives Mius-Front, and `GT_IMAGE` plays another battle description, such as a mission's.
- `gtctl run` and `gtctl stop` work on Windows.

### Fixed

- A tank with a clutch-brake gearbox, such as the KV, turns while it drives.
- `gtctl` finds Proton in a Steam library other than the game's.

## [1.0.0] - 17:32 CET 19-12-2026

### Added

- Mod loader for Graviteam Tactics: Tunisia 1943: a `dinput8.dll` that loads every mod in `modkit/mods`.
- Mod API in one C header: engine objects, message hooks, keys and mouse, vehicles, soldiers, camera, 2D drawing.
- Console for the running game: read and write memory, call functions, press keys.
- `gtctl`: play a battle without a window, send console commands, take screenshots.
- `gtdata` and `gtre`: read the game's packs and configs, decompile its libraries.

[1.0.2]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.2
[1.0.1]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.1
[1.0.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.0
