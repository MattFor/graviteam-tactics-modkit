# Writing a mod

A mod is one DLL in `<game>/modkit/mods`. The loader loads every DLL there after the engine has started and calls
its `gtm_mod_init`. The interface is one C header, [include/gtmod.h](../include/gtmod.h). Each function has its
description there.

## Start

1. Copy `include/gtmod.h` and `mods/example/example.cpp` into a folder of your own. Rename the `.cpp` file.
2. Build it. Link with `-static`: the game folder has no MinGW runtime DLLs.
3. Copy the DLL to `<game>/modkit/mods` and start the game.

```sh
x86_64-w64-mingw32-g++ -std=c++20 -shared -static -o my-mod.dll my-mod.cpp
cp my-mod.dll "$(tools/gtctl path)/modkit/mods/"
```

[Direct Control](https://github.com/MattFor/graviteam-tactics-direct-control) is a full mod in a repository of its
own, with CMake, a settings file, a battle test and a release.

## What a mod can do

| Task                               | Functions                                                                            |
|------------------------------------|--------------------------------------------------------------------------------------|
| Run code each frame or on an event | `on_message`: before or after any message handler of any engine object               |
| Find engine objects                | `find`, `module`                                                                     |
| Read the keyboard and the mouse    | `key_down`, `key_pressed`, `mouse_delta`                                             |
| Take keys away from the game       | `capture_key`                                                                        |
| Press the game's own controls      | `control`                                                                            |
| Work with units                    | `selected`, `select`, `vehicle_of`, `unit_name`, `unit_is_players`                   |
| Drive a vehicle                    | `vehicle_take`, `vehicle_input`, `vehicle_state`, `vehicle_shell`, `vehicle_release` |
| Move a soldier on foot             | `soldier_take`, `soldier_input`, `soldier_state`, `soldier_release`                  |
| Move the camera                    | `camera_set`, `camera_get`, `camera_fov`                                             |
| Find what the player aims at       | `ray_hit`, `ground_hit`, `screen_point`                                              |
| Draw text and lines on the screen  | `draw_text`, `draw_line`, `draw_size`                                                |
| Change engine code                 | `hook_call`, `hook_vtable`                                                           |
| Talk to a shell                    | `log`, `add_command`                                                                 |

`mods/example` is 50 lines. Direct Control uses most of the table.

## Rules

- `gtm_mod_init` and every handler run on the game's main thread. Call the API only from there.
- Return 0 from `gtm_mod_init` to stay loaded. Compare `api->version` with `GTM_API_VERSION` first.
- Do nothing in `DllMain` but read your own settings.
- The engine makes its objects when a battle loads and frees them when it ends. Do not keep an object pointer from
  one frame to the next: call `find` again, or `vehicle_taken` and `soldier_taken` for the player's unit.
- Draw only in a handler of the `render` message of `i_cursor:cursor`. With `GTM_AFTER` the drawing lies over the
  game's own interface.
- A hook that you set with `on_message` outlives its object: the loader installs it again each time the object
  appears.
- The game's "tick" messages carry the frame time as a float at `message + 0x10`, in seconds of game time.
- What the API does not cover, a mod reaches through `find` and offsets of its own. Keep such offsets in one place:
  they change with each game build. [docs/engine.md](engine.md) tells how to find them.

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

`gtctl run` hides the game on Linux only. `gtctl` is not tested on Windows yet.
