# Console

The loader runs commands in the game while it plays. Use them to look at engine objects, to try a function call
before the code for it exists, and to script a test.

## gtctl

`tools/gtctl` is the shell side of the console. It finds the game through the Steam libraries. Set `GT_GAME_DIR` (and
on Linux `GT_PROTON`) when it finds the wrong one. `GT_APP=312980` picks Mius-Front and `GT_APP=286280` Steel Armor;
Tunisia 1943 (549080) is the default. On Windows, `run` opens the game in its own window, and `shot` does not work.

| Command                               | Effect                                                                                                        |
|---------------------------------------|---------------------------------------------------------------------------------------------------------------|
| `gtctl path`                          | Print the game folder                                                                                         |
| `gtctl run [-p PROFILE] [--size WxH]` | Start the tactical battle saved last. On Linux: hidden (gamescope), sound to a null sink                      |
| `gtctl cmd COMMAND... [-t SECS]`      | Run one console command, print the answer. Exit 1 when the answer is an error                                 |
| `gtctl wait REGEX [-t SECS]`          | Wait for a new line in `modkit.log`. `--engine`: the game's log. `--all`: from the start. Exit 124 on timeout |
| `gtctl shot FILE.png`                 | Screenshot of the game that `run` started                                                                     |
| `gtctl stop`                          | Stop the game that `run` started                                                                              |
| `gtctl sandbox DIR`                   | Copy the game for tests: hard links, with profiles, settings and logs of its own. DIR is on the game's disk   |
| `gtctl run --menu`                    | Start at the game's menu. Only in a sandbox: a battle from the menu replaces the player's autosave            |

`run` uses a copy of the profile (`users/profiles/modtest`), so a test never changes the real saves. Save a quick
battle in the game once: `run` starts that one.

`GT_IMAGE` plays another battle description, a path in the game folder. Each mission pack holds one:
`gtdata unpack data/oprum/shared/missions/tr02_attack_gravi.mispack DIR` writes it to `DIR/tacimage/tacgame_image`.
Copy it into the game folder and pass that path.

With Proton Experimental 11, Mius-Front often stops at its start after `Load data layouts`, also without the modkit.
Wine deadlocks there between two threads of the game. Proton 10.0 starts it each time: set `GT_PROTON` to its
folder. Proton 10.0 replaces a prefix that a newer Proton made; the game keeps its saves in its own folder.

`run` never opens the game's menu. A battle that starts from the menu runs on the real profile, and it replaces the
saved battle and the autosave there.

`stop` ends the game without a normal exit. The game then keeps the engine log of that run as
`out/common_engine_crash_*.log`. These files do not show a crash.

A battle starts in its deployment phase. `gtctl cmd control do_pause` ends the deployment, and a second call starts
the clock.

## Protocol

`gtctl cmd` is a thin layer over two files in `<game>/modkit`, so any program can use the console.

1. Write `command.txt` with one command a line: `ID COMMAND ARGS`. Write it under another name and rename it, so the
   game never reads half a file.
2. The game reads the file ten times a second, deletes it and runs the lines on its main thread.
3. The answer goes to `modkit.log`. Each answer line starts with `[ID]`, and the last one is `[ID] done`.

An answer that starts with `error:` is a failure.

## Addresses

Every address argument is an expression. Numbers are hexadecimal.

| Term              | Value                                                                            |
|-------------------|----------------------------------------------------------------------------------|
| `1c0`, `0x1c0`    | A number                                                                         |
| `adv_physic`      | The base address of a loaded game library                                        |
| `unit_position`   | A name of `loader/build.h`, as this build of the game has it. Tactics games only |
| `@class:instance` | An engine object, such as `@i_gamecam:gamecam`                                   |
| `[X]`             | The pointer stored at address X                                                  |
| `$0` .. `$7`      | Eight buffers of 256 bytes for output parameters                                 |
| `%`               | The result of the last `call`                                                    |
| `A+B`, `A-B`      | Sum and difference, no spaces                                                    |

The loader checks that memory is readable or writable before it touches it. A bad address in `call` is not checked:
it stops the game.

## Commands

| Command                       | Effect                                                                                                                 |
|-------------------------------|------------------------------------------------------------------------------------------------------------------------|
| `help`                        | List all commands, with those that mods added                                                                          |
| `read TYPE ADDRESS [COUNT]`   | Print values. TYPE: `u8 u16 u32 i32 u64 f32 f64 ptr str`. COUNT is decimal                                             |
| `write TYPE ADDRESS VALUE...` | Write values of that type                                                                                              |
| `dump ADDRESS [LENGTH]`       | Hex dump                                                                                                               |
| `call ADDRESS [ARG...]`       | Call a function with up to eight arguments, print `rax`                                                                |
| `callf ADDRESS [ARG...]`      | The same, print the float result                                                                                       |
| `objects [TEXT]`              | Engine objects whose `class:instance` name holds TEXT                                                                  |
| `crew VEHICLE`                | The places of its crew and their weapons, such as `crew tec_18882221`                                                  |
| `damage VEHICLE`              | How damaged its parts are from 0 to 1, its fuel, and its ammunition with the names and the kind                        |
| `sight VEHICLE`               | The sights of its crew, where its shell is after 1000 m, and where a shell hits now                                    |
| `messages OBJECT`             | The message handlers of an object                                                                                      |
| `links OBJECT`                | The objects it points to, with the offset of each pointer                                                              |
| `control NAME [down\|up]`     | Trigger a control of the game by name. Without a state: press and release                                              |
| `key VK [down\|up]`           | Press a key or mouse button through the game's own input code. VK is decimal, or hex with `0x`                         |
| `mouse [DX DY]`               | Move the mouse for the mods, in counts. Without numbers: how far it moved since the last time, and if the cursor shows |

An argument of `call` is an address expression, `f:1.5` for a float or `s:text` for a C string. `ptr` values print as
`library+offset` when they point into a game library. A call that crashes prints an error, and the game goes on.

## Examples

```sh
gtctl cmd objects i_techn                              # the vehicles of the battle
gtctl cmd messages @i_gamecam:gamecam                  # what the camera object handles
gtctl cmd read f32 @i_techn:tec_18882221+unit_position 3         # the position of one vehicle
gtctl cmd read f32 '[@i_select:select+select_current]+unit_position' 3      # the position of the selected unit
gtctl cmd call '[[@i_select:select]+select_vt_set]' @i_select:select @i_techn:tec_18882221 0 0    # select a unit
gtctl cmd control do_pause                             # the pause key
gtctl cmd key 0x57 down                                # hold W
gtctl cmd mouse 400 -30                                # mouse movement for the mods
```

The offsets in the examples are those of [docs/engine.md](engine.md).
