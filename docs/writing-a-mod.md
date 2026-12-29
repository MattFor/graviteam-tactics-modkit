# Writing a mod

A mod is one DLL in `<game>/modkit/mods`. The loader loads every DLL there after the engine has started and calls
its `gtm_mod_init`. The interface is one C header, [include/gtmod.h](../include/gtmod.h). Each function has its
description there.

## Start

1. Copy `include/gtmod.h` and `mods/example/example.cpp` into a new folder. Rename the `.cpp` file.
2. Build it. Link with `-static`: the game folder has no MinGW runtime DLLs.
3. Copy the DLL to `<game>/modkit/mods` and start the game.

```sh
x86_64-w64-mingw32-g++ -std=c++20 -shared -static -o my-mod.dll my-mod.cpp
cp my-mod.dll "$(tools/gtctl path)/modkit/mods/"
```

Steel Armor is a 32-bit game and needs a DLL of its own from the same source:

```sh
i686-w64-mingw32-g++ -std=c++20 -shared -static -msse2 -mstackrealign -o my-mod.dll my-mod.cpp
```

[Direct Control](https://github.com/MattFor/graviteam-tactics-direct-control) is a full mod in a repository of its
own, with CMake, options, a battle test and a release.
[Minimap](https://github.com/MattFor/graviteam-tactics-minimap) and
[Cheat Menu](https://github.com/MattFor/graviteam-tactics-cheat-menu) are small ones, one source file each.

## What a mod can do

| Task                               | Functions                                                                             |
|------------------------------------|---------------------------------------------------------------------------------------|
| Run code each frame or on an event | `on_message`: before or after any message handler of any engine object                |
| Find engine objects                | `find`, `module`                                                                      |
| Read the keyboard and the mouse    | `key_down`, `key_pressed`, `mouse_delta`, `mouse_hold`                                |
| Take keys away from the game       | `capture_key`                                                                         |
| Press the game's own controls      | `control`                                                                             |
| Know when a menu covers the battle | `in_battle`                                                                           |
| Give the player options            | `menu`, `menu_show`, `key_name`                                                       |
| Work with units                    | `selected`, `select`, `units`, `vehicle_of`, `unit_name`, `unit_is_players`           |
| Know what the player's side sees   | `unit_spotted`, `battle_area`, `ground_height`                                        |
| Show damage, fuel and ammunition   | `vehicle_damage`, `vehicle_fuel`, `vehicle_shell_info`                                |
| Build a sight                      | `vehicle_sight`, `shell_path`, `shell_hit`                                            |
| Cheat                              | `unit_protect`, `unit_refill`, `unit_repair`, `vehicle_reload`                        |
| Drive a vehicle, a gun or a plane  | `vehicle_take`, `vehicle_input`, `vehicle_state`, `vehicle_kind`, `vehicle_release`   |
| Choose who aims and what fires     | `vehicle_place`, `vehicle_weapon`, `vehicle_use`, `vehicle_fire`, `vehicle_shell`     |
| Move a soldier on foot             | `soldier_take`, `soldier_input`, `soldier_state`, `soldier_weapon`, `soldier_release` |
| Throw a grenade                    | `soldier_throw`                                                                       |
| Get into a vehicle and out         | `soldier_mount`, `soldier_dismount`, `vehicle_seat`                                   |
| Look through a soldier's eyes      | `soldier_eye`                                                                         |
| Move the camera                    | `camera_set`, `camera_get`, `camera_fov`                                              |
| Find what the player aims at       | `ray_hit`, `ground_hit`, `screen_point`                                               |
| Draw on the screen                 | `draw_string`, `text_width`, `draw_rect`, `draw_rects`, `draw_line`, `draw_size`      |
| Play with others                   | `session`, `hand_get`, `hand_set`, `unit_damage_get`, `unit_damage_set`               |
| Change engine code                 | `hook_call`, `hook_vtable`                                                            |
| Talk to a shell                    | `log`, `add_command`                                                                  |

`mods/example` is 50 lines. Direct Control uses most of the table.

## Options

The options of all mods are in one menu, and the player opens it with `Insert`. A mod gives it an array of rows: keys,
switches, numbers, choices, text and actions. Each row points to a `float` of the mod, and a text row to its characters.
A row with the label `""` is not in the menu until it gets another label.

```c
static float size = 300, key = 'M';

static gtm_option page[] = {
	{ GTM_NUMBER, "map", "size", "Size", &size, 160, 700, 20, NULL },
	{ GTM_KEY, "keys", "toggle", "Show or hide the map", &key, 0, 0, 0, NULL },
};

api->menu( "My Mod", page, 2, NULL, NULL );    // in gtm_mod_init
```

The loader reads the values from `modkit/mods/<mod>.ini` in that call and writes a value when the player changes it. A
row without a key name, such as an action, is not saved.

## Rules

- `gtm_mod_init` and every handler run on the game's main thread. Call the API only from there.
- Return 0 from `gtm_mod_init` to stay loaded. First check that `api->version` is not below the version the mod
  needs. A newer loader keeps every function of the older ones.
- Give captured keys and the cursor back while `in_battle` is 0. The player needs them for the menu.
- A mod that crashes in a handler, a command or an option is switched off until the next start of the game. The loader
  writes the place of the crash to `modkit/modkit.log`, gives the mod's keys back and releases its unit. A crash in a
  function that the mod put into the engine with `hook_call` or `hook_vtable` still ends the game.
- Do nothing in `DllMain`.
- The engine makes its objects when a battle loads and frees them when it ends. Do not keep an object pointer from
  one frame to the next: call `find` again, or `vehicle_taken` and `soldier_taken` for the player's unit.
- Draw only in a handler of the `render` message of `i_cursor:cursor`. With `GTM_AFTER` the drawing lies over the
  game's own interface.
- A hook set with `on_message` outlives its object: the loader installs it again each time the object
  appears.
- `gtm_message_seconds` gives the game time that a "tick" message is for.
- Steel Armor has no planes and no pillboxes, and its helicopters do not turn their nose to the aim point.
- `session( -1 )` tells whether a multiplayer battle runs. Then the units of other players are not the mod's to change.
- What the API does not cover, a mod reaches through `find` and places of its own. They change with each game build, so the
  mod finds them at its start with `engine_find` and a map of its own. `tools/gtmap build` makes the map from `PLACE` lines
  in a header (`--header`, `--map`), with a file that says what the names mean (`--spec`). `src/places.h`, `tools/places.py`
  and `find_places()` of the [performance mod](https://github.com/MattFor/graviteam-tactics-performance) are a small example.
- To hook a function that is not virtual, use `hook_calls`: it finds each call of it. A mod with the addresses of the calls
  breaks when the compiler copies one.

## Test loop

The console makes the loop short. No window opens, and no sound plays.

```sh
tools/gtctl run                                  # start the saved battle
tools/gtctl wait --all 'mod my-mod.dll: loaded'  # the loader's line in modkit/modkit.log
tools/gtctl cmd control do_pause                 # end the deployment
tools/gtctl cmd speed                            # a command that the mod added
tools/gtctl shot look.png
tools/gtctl stop
```

Write the facts that a test needs into a console command of the mod, as the `state` command of Direct Control does.
Then a test is a shell script that sends keys and compares numbers: see its `tests/battle`, and `tests/loader` here.

`gtctl run` hides the game on Linux only. On Windows the game opens in a window and stops while another window is in
front, and `gtctl shot` does not work.
