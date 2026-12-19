# Engine

What the modkit knows about GRAVITECH3, the engine of Graviteam Tactics. All of it comes from reverse engineering,
and each fact here was confirmed in the running game with the [console](console.md).

## Game builds

The loader fits one build of the engine:

| Game                            | Engine          | Build                                | Modkit       |
|---------------------------------|-----------------|--------------------------------------|--------------|
| Graviteam Tactics: Tunisia 1943 | GRAVITECH3 6.02 | `Dec 18 2026 16:03:54 final release` | 1.0.2        |
| Graviteam Tactics: Mius-Front   | GRAVITECH3 6.02 | `Dec 18 2026 16:03:54 final release` | 1.0.2        |
| Graviteam Tactics: Tunisia 1943 | GRAVITECH3 6.02 | `Nov 21 2026 16:21:40 final release` | 1.0.0, 1.0.1 |
| Graviteam Tactics: Mius-Front   | GRAVITECH3 6.02 | `Nov 21 2026 16:21:40 final release` | 1.0.1        |

Both games ship the same libraries, byte for byte.

The game writes its build to `out/common_engine.log` at each start. `loader/build.h` holds the link time stamp and
the size of each game library, with every address and offset that the loader uses. When one library differs, the
loader writes one line to `modkit/modkit.log` and does nothing more. The game then runs without mods.

## Libraries

The game's code is in `bin/rel/x64/*.codelib`. Each is a Windows DLL. The modkit uses eight of them:

| Library        | Holds                                      |
|----------------|--------------------------------------------|
| `base_main`    | The window message pump of the main thread |
| `base_shell`   | The object manager                         |
| `basic_input`  | Keyboard and mouse                         |
| `basic_game`   | The camera                                 |
| `basic_render` | 2D text and lines                          |
| `basic_physic` | Shells in flight                           |
| `adv_physic`   | Vehicles, soldiers and their weapons       |
| `adv_game`     | The flight tables of each weapon and shell |

The other eight are not explored yet. Their names say what to expect: `adv_interf`, `adv_opgame`, `adv_qbattle`,
`adv_render`, `base_encycl`, `base_updater`, `basic_sound`, `basic_steam`.

The game is a set of programs in `root/programs.flatdata`. Steam starts `opgame`, the menu and the operational map.
A battle is `tacgame`. Each change of program is a new process, so the loader starts again in each one.

The loader is a `dinput8.dll` in the game folder. `basic_input` imports one function from that DLL, so Windows and
Wine load the loader, and it passes the call on to the system's DLL. It then replaces `PeekMessageA` in the import
table of `base_main`. That gives it a call on the main thread once a frame.

## Objects and messages

One object manager owns every engine object. An object has a class and an instance name, written `class:instance`:
`i_gamecam:gamecam`, `i_select:select`, `i_techn:tec_18882221`.

- `objects`, `messages` and `links` of the console list them, their handlers and their pointers to each other.
- Objects talk through named messages. The manager sends `tick` to most objects once a frame.
- Each object has a table of handlers by message name. The manager also keeps a flat list of object and handler
  pairs for the messages of a frame. A message hook must replace the handler in both.

| Where                    | Offset                                                                               |
|--------------------------|--------------------------------------------------------------------------------------|
| The manager              | A pointer at `base_shell+0xcb448`                                                    |
| Find an object           | Manager vtable `+0x48`: `find(manager, const char* key[2])`                          |
| Object name              | `+0x08`, `char[0x40]`                                                                |
| Handlers and their names | `+0x80` and `+0x98`, count at `+0x8c`                                                |
| Links to other objects   | `+0xe0`, 0x30 bytes each (class, instance, address of the pointer), count at `+0xe8` |
| Message name             | `message + 0x08`                                                                     |

## Input

1. `i_input:input` gets each window message in a `winmes` message. It makes a record for a key or a button.
2. It sends the records to `i_proxy:proxy` in a `setinput` message.
3. `i_redef:redef` maps a record to a control name such as `do_pause`, from the key table in
   `data/common/shared/config/proxy_temp.cfgpack`.
4. `i_user:user` gets the record and the control name.

The loader filters `setinput` to hide keys from the game, and reads raw mouse movement from `winmes`. `gtdata config`
prints the key table.

## Units

A vehicle or a gun is an `i_techn` object, a soldier an `i_human`. `loader/build.h` has the offsets for position,
speed, side, the driver's controls, turrets, weapons and shells.

- The driver AI of a vehicle writes steering, levers, gas, clutch and brake in each simulation step. The physics
  reads them after it. The loader hooks each call to the driver AI and writes the player's values after it.
- The gearbox stays with the engine: it shifts by itself from the direction and the gas.
- A lever at 1 is released. A lower value slows its track, and below zero brakes or reverses it. A clutch-brake
  gearbox, such as the KV's, turns a moving tank only below zero.
- Turrets ("heads"), weapons, shell types and crew places are arrays behind pointers in the vehicle.
- The gunner AI aims and fires through two slots of the vehicle's vtable. The loader guards both for the player's
  vehicle and calls the original aim function with the player's target.
- The crew loads a shell only on request, and one round uses the request up.
- A shell leaves along the barrel's axis. The gunner AI allows for its drop, and the loader does the same:
  `i_weapons:weapons` gives the flight time to a point from its tables, and the shell falls
  `0.5 * drop * time * time`. The drop factor is a field of the shell type: 8 for the Sherman's AP round, where
  gravity alone gives 9.8.
- `i_shellphys` creates each shell and bullet with a start point, a direction and a speed.

A soldier thinks in every simulation step while he is on foot: a state machine chooses where he goes, his pose and
his gait. The loader hooks each call to it.

- Before it, the loader writes orders in the form the game's own code uses. They are a point to go to, an aim
  vector, a pause of his target choice and shots to fire. Each runs out within a second, so the AI has him back
  when the mod stops.
- After it, the loader changes the pose and gait bits the think chose: stay or lie, move or fast.
- Fire near a soldier raises his suppression. Above 1 he lies in panic and follows no order. The loader holds it at
  0 for the player's soldier.
- A soldier in a vehicle, wounded or in a scripted move is left alone.
- His weapons and shell types have the same form as a vehicle's. Index 0 is his firearm; grenades are separate.

## Drawing

`i_simplefont:simplefont` draws text and `i_lines2d:lines2d` draws lines, both in screen pixels. They work only while
the engine draws a frame. The `render` message of `i_cursor:cursor` is such a moment, late in the frame.

## Camera

`i_gamecam:gamecam` is the camera. Its free mode has a position, a yaw and a pitch, and the game keeps the eye a set
height above the ground. `camera_set` writes all four before the camera's own `tick`. The vertical field of view is
one float, and the game leaves a new value alone: `camera_fov` zooms with it.

## Data files

| File                          | Format                                                                     | Tool                         |
|-------------------------------|----------------------------------------------------------------------------|------------------------------|
| `*.flatdata`                  | A pack: `AZP3`, a file count, then a table of 0x80 bytes a file at the end | `gtdata ls`, `gtdata unpack` |
| `*.cfgpack`, configs in packs | A compiled config: `AZCF`, sections of named values or table rows          | `gtdata config`              |
| `*.codelib`                   | Windows DLLs                                                               | `gtre decompile`             |

`gtdata` reads text as code page 1251.

## A new game build

When the game updates, the loader turns itself off. To bring it back:

1. Read the new time stamps and sizes: `objdump -p FILE.codelib | grep -E 'Time/Date|SizeOfImage'`. Put them in
   `libraries[]` of `loader/build.h`.
2. Decompile the libraries that changed: `tools/gtre decompile adv_physic basic_game`. It needs Ghidra.
3. Find each address of `build.h` again. `tools/gtre fn LIBRARY /REGEX` finds a function by a string or a constant
   that it uses. An object that grew moves every field after the new one. A virtual function can move to another
   slot. The compiler can copy a call into more than one place: list each copy in `techn_drive_calls` and
   `human_think_calls`. `techn_size` and `human_size` are the sizes the game allocates for a vehicle and a soldier.
4. Check each one in the running game before any code writes to it: `read` the field and compare it with what the
   screen shows. A name or a count next to a field is a good check that the address is right.
5. Run `tests/loader`, then the battle test of each mod. They need a saved quick battle.

The decompiled listings are made from the game's files. They stay in `~/.cache/graviteam-tactics-modkit`, outside
the repository.
