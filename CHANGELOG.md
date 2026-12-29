# Changelog

## [1.5.0] - 22:36 CET 29-12-2026

### Added

- The loader works with new builds of the Graviteam Tactics games without an update of the modkit. It finds its places in the
  engine at each start. The 28 December 2026 build works.
- `gtmod.h`: `engine_find` does the same for the places of a mod, and `hook_calls` hooks each call of a function.
- `gtmod.h`: `mouse_hold` hides the cursor while the mouse turns a view.
- `tools/gtmap` makes the map of the engine that this needs.
- In the console, the names of `loader/build.h` are addresses, and `mouse` without numbers prints how far the mouse moved.

### Changed

- A place that is not found switches off what needs it, not the whole loader.
- Multiplayer versions before 1.6.0 do not load: they write to wrong places in a new build of the game.

### Fixed

- A `gtctl` sandbox of Steel Armor has its own copy of the loader. Before, an install into the sandbox also changed the game.
- `mouse_delta` counts all movements of a fast mouse. It counted one for each group of them, so a view moved in jumps.

## [1.4.1] - 16:11 CET 27-12-2026

### Fixed

- The loader works with the 27 December 2026 update of Graviteam Tactics: Tunisia 1943 and Mius-Front. The 18 December
  2026 build still works.

## [1.4.0] - 02:07 CET 27-12-2026

### Added

- Steel Armor: Blaze of War. The loader of this game is `x3daudio1_7.dll`, in the zip with `-steel-armor` in its name.
- `gtctl` plays a battle of Steel Armor with `GT_APP=286280`.
- `gtmod.h`: `GTM_METHOD` and `gtm_message_seconds`, for mods that also run in the 32-bit game.

### Fixed

- A camera position that is not a number does not stop the game.
- A soldier who needs long to take a grenade out still throws it.

## [1.3.1] - 20:19 CET 26-12-2026

### Fixed

- On Windows, mods control vehicles and soldiers. A unit could be taken over there, but it did not obey.
- `gtctl stop` also stops a battle that was started from the menu on Windows.

## [1.3.0] - 15:21 CET 26-12-2026

### Added

- Options menu: rows for text, with stars for a password, and rows that a mod can hide.
- Mods can draw many boxes in one call. The minimap needs a sixth of the time.
- Functions for a multiplayer mod: what each player steers, the damage of a unit as data, and whether a battle has more than one player.

### Changed

- The mod API has version 4. Mods for older versions still load.
- In a multiplayer battle, mods cannot protect, repair or refill units unless the host allows cheats.

## [1.2.0] - 12:48 CET 26-12-2026

### Added

- Options menu: `Insert` opens one menu in the game with a page for each mod. It changes keys and values and saves them.
- Mods can show the damage, the fuel and the crew of a vehicle, and the name and the kind of each shell type.
- Mods can look through the sights of a vehicle and the eyes of a soldier, and know where a shell will hit.
- Mods can see what the player's side has spotted, the battle area and the height of the ground.
- Mods can protect, repair and refill units, and load weapons at once.
- Mods can draw filled boxes and text of any size.
- The console commands `damage` and `sight`.

### Changed

- The mod API has version 3. Mods for version 2 still load.
- The aim point is the exact surface of a unit, a building or a tree. It was a ball around a unit.
- A camera that a mod sets stays where the mod puts it, also inside a vehicle. The game moved it up to 3 m away.

### Fixed

- A mod that crashes is switched off, and the game goes on. The game closed before.
- A console call that crashes prints an error. The game closed before.
- A soldier that a mod controls always sprints when he runs. He often only jogged.
- A soldier starts to move sooner after a shot.
- Two mods can use the same key and the mouse at the same time.
- A key that was held while a mod took it over does not stay pressed in the game.

## [1.1.0] - 07:16 CET 22-12-2026

### Added

- Mods can use every place of a vehicle's crew and every weapon, not only the main gun: `vehicle_place`, `vehicle_weapon`, `vehicle_use`, `vehicle_fire`.
- Mods can drive cars and half-tracks, push and turn towed guns, carry mortars and tripod guns, and fly aircraft.
- Mods can let a soldier throw grenades, and get into vehicles and out: `soldier_throw`, `soldier_mount`, `soldier_dismount`, `vehicle_seat`.
- `in_battle` tells a mod when a menu or the map covers the battle. `unit_at` lists the units.
- The console command `crew` lists the crew of a vehicle and its weapons.
- `gtctl sandbox DIR` makes a copy of the game for tests, and `gtctl run --menu` starts such a copy at its menu.
- Two games in different folders can run at the same time under `gtctl`.
- Release files carry a build provenance attestation. Check one with `gh attestation verify FILE -R MattFor/graviteam-tactics-modkit`.

### Changed

- The mod API has version 2. Direct Control 1.0.0 does not load with it: update it to 1.1.0.
- Mortars, howitzers and guns with several charges fire in the right arc, with the charge that reaches the target.

### Fixed

- `reload` in the state of a vehicle tells the seconds until the weapon is loaded. It was 0 or -1.
- The gunner of a taken vehicle goes inside when he stands in the open hatch. His gun did not turn or fire before.
- The driver and the gunners stay in a taken carrier. The AI of their squad sent them out.
- A taken gun or mortar stays where the player puts it, also when its squad marches on. Its crew did not get ready to fire.
- A machine gun in a pillbox obeys the player.
- Time runs at normal speed while a mod has a unit. Some missions speed a calm time up by themselves.
- The round count of a soldier holds every type of shell that fits his weapon.
- A camera that a mod puts high above the ground does not open the map of the game.
- Linux: the game no longer hangs at its start, or on the way back from a battle to the menu. Wine and libX11 have a deadlock there, also without mods. The new `dbghelp.dll` prevents both.
- `gtdata unpack` writes only inside the given folder, also when a pack holds names such as `..`.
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

[1.5.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.5.0
[1.4.1]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.4.1
[1.4.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.4.0
[1.3.1]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.3.1
[1.3.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.3.0
[1.2.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.2.0
[1.1.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.1.0
[1.0.2]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.2
[1.0.1]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.1
[1.0.0]: https://github.com/MattFor/graviteam-tactics-modkit/releases/tag/v1.0.0
