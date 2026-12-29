# Engine

What the modkit knows about GRAVITECH3, the engine of Graviteam Tactics. All of it comes from reverse engineering,
and each fact here was confirmed in the running game with the [console](console.md).

## Game builds

The loader finds its places in the engine by itself at each start, also in a build that is newer than the loader:

| Game                                           | Engine          | Builds                                           |
|------------------------------------------------|-----------------|--------------------------------------------------|
| Graviteam Tactics: Tunisia 1943 and Mius-Front | GRAVITECH3 6.02 | Tested: 21 November, 18, 27 and 28 December 2026 |
| Steel Armor: Blaze of War                      | GRAVITECH2 5.81 | Linked on 26 September 2015. It gets no updates  |

Both Graviteam Tactics games ship the same libraries, byte for byte. Steel Armor has an older, 32-bit build of the same
engine: see [Steel Armor](#steel-armor). The game writes its build to `out/common_engine.log` at each start.

### How the loader finds a place

A place is the address of a function, the offset of a field, the size of a structure or the slot of a virtual function.
`loader/build.h` has one `PLACE( name, number )` line for each.

1. `tools/gtmap` reads the libraries of one known build. It follows the engine's class names through the code, so it knows
   which instructions use which place. It writes `loader/engine.map`: some hundred functions as short codes without
   addresses, and the instructions in them that hold a place.
2. At its start, the loader reads the libraries of the game in the same way. It finds the function that is most like each
   one of the map. Then it reads the number out of the same instruction.
3. The instructions vote. A number counts when it has at least two times the votes of all others. If not, the place is not
   found.

In the build that the map was made from, the loader takes the numbers of `build.h` and reads no code. In another one, this
takes about one second. `modkit/modkit.log` says how many places are not found, and their names.

A place that is not found switches off only what needs it: a field reads as zero, and a function does nothing. When the
base of the engine's object system is not found, the loader does nothing at all, and the game runs without mods.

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

`dbghelp.dll` beside it is for Wine only. The first call that asks for the desktop window loads Wine's built-in
cursors under a lock. The game makes this call from two threads at its start, and one of them holds the DLL loader's
lock: each then waits for the other, and the process hangs. `base_main` imports `dbghelp`, so the stand-in loads before the
second thread exists. It asks for the desktop window once, then passes every call on to the system's `dbghelp`.

There is a second deadlock in libX11, on the way back to the menu. One thread loads a cursor and holds the lock of
libX11 while it waits for the lock of the dynamic linker. Another thread unloads the Vulkan driver, holds the linker's
lock and waits for the lock of libX11. The stand-in keeps one Vulkan instance, so the driver is never unloaded.
Under Wine the loader also saves the DLL order for `starter_x64.exe` in the prefix's registry.

## Objects and messages

One object manager owns every engine object. An object has a class and an instance name, written `class:instance`:
`i_gamecam:gamecam`, `i_select:select`, `i_techn:tec_18882221`.

- `objects`, `messages` and `links` of the console list them, their handlers and their pointers to each other.
- Objects talk through named messages. The manager sends `tick` to most objects once a frame.
- Each object has a table of handlers by message name. The manager also keeps a flat list of object and handler
  pairs for the messages of a frame. A message hook must replace the handler in both.

| Where                    | Offset                                                                               |
|--------------------------|--------------------------------------------------------------------------------------|
| The manager              | A pointer at `base_shell+0xd2458`                                                    |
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
- A wheel reads only the steering value, a track only its lever. A half-track has both.
- Turrets ("heads"), weapons, shell types and crew places are arrays behind pointers in the vehicle. A place names
  the head it turns. Its weapons are those of that head, then its own loose ones, such as smoke launchers.
- The gunner AI aims and fires through two slots of the vehicle's vtable. The loader guards both for the place the
  player has and calls the original aim function with the player's target. The other places fight on.
- A towed gun rolls when the driver AI asks for it and enough fit men stand at its trails. A mortar or a tripod gun
  does not roll: its crew picks it up and carries it, at most 20 m at a time.
- A march order of the squad goes on when a mod takes one of its guns: the driver AI rolls the gun on or carries it on,
  and the gunner is not ready until it stands. The loader stops both. The same AI sends the crew out of a carrier.
- A pillbox has no driver AI. It has a branch of its own in the vehicle step, with a hook of its own.
- Aircraft have no flight physics. The AI fills a command with a direction and a speed, and the engine turns the
  plane towards it. The loader changes that command.
- A weapon works only when its man is on the right side of the hatch: outside for a roof gun, inside for a turret. The
  loader sends him there. An animation can hold the loading up: a Ratel's missile takes 190 seconds.
- An aircraft without an order waits, also beyond the edge of the map. The loader gives a taken one the task to fly.
- The crew loads a shell only on request, and one round uses the request up.
- A shell leaves along the barrel's axis. The gunner AI allows for its drop, and the loader does the same:
  `i_weapons:weapons` gives the flight time to a point from its tables, and the shell falls
  `0.5 * drop * time * time`. The drop factor is a field of the shell type: 8 for the Sherman's AP round, where
  gravity alone gives 9.8.
- A shell type with several charges has one speed for each, and a flag for a high arc. The loader takes the strongest
  charge that reaches the point within the elevation of the mount.
- `i_shellphys` creates each shell and bullet with a start point, a direction and a speed. Drag takes speed off:
  `distance = v0 / k * ln( 1 + k * t )`, with `k` from the shell type. Wind moves the shell sideways. `shell_path` and
  `shell_hit` use the same formula.
- The parts that a hit can break are a tree in the vehicle. Each has a level from 0 to 1 and a function that takes its
  hits. Direct hits arrive in a list that the vehicle works off once a step. Blast, the wave of an explosion and
  splinters come through three vtable slots.
- A shell type has a reserve and the ready racks. The crew loads faster from a rack, and fills it from the reserve.

A soldier thinks in every simulation step while he is on foot: a state machine chooses where he goes, his pose and
his gait. The loader hooks each call to it.

- Before it, the loader writes orders in the form the game's own code uses. They are a point to go to, an aim
  vector, a pause of his target choice and shots to fire. Each runs out within a second, so the AI has him back
  when the mod stops.
- After it, the loader changes the pose and gait bits the think chose: stay or lie, move or fast.
- Two animations fit "stay + fast": a jog of 3 m/s, and the sprint of 4.5 m/s, which also has the bit "under fire".
  Without that bit the game takes either.
- The points on his body, such as `head2` for the eyes, have names. A vtable slot gives their place in his model.
- Fire near a soldier raises his suppression. Above 1 he lies in panic and follows no order. The loader holds it at
  0 for the player's soldier.
- A soldier in a vehicle, wounded or in a scripted move is left alone.
- His weapons and shell types have the same form as a vehicle's. Index 0 is his firearm, index 1 his grenades.
- The engine's own throw needs a target unit. The loader plays its animation without one and lets go of the grenade
  at the moment the animation marks.
- To get in, he gets the vehicle and a place, walks there and sits down by himself.

## Interface

`i_intereff:intereff` holds the state of the battle's interface: deployment, battle or statistics, the menu, the
message box, and the save before it leaves. `i_mapeff:mapeff` tells whether the map covers the screen. `in_battle`
reads both. The game opens and closes the map by the height of the camera, unless a mod holds the camera.

## Orders, time and the end of a battle

- `i_formation:formation`, vtable `+0x80`, takes every order: of the player, of the computer's commander, of the units
  themselves. It gets the place, the direction, the type (0 to 37) and the list of units.
- In the deployment the interface does not give orders. `i_aiplacer:aiplacer`, vtable `+0x18`, puts one squad into a cell.
- `i_ctrltimer:ctrltimer`, vtable `+0x28`, stops and starts the time.
- `i_trigman:trigman` counts down to the end at `+0x2a8` (seconds, -1 without an end in sight) and sets the byte `+0xf51`
  when the battle is over.

Two PCs that run the same battle with the same orders stay nearly the same, not exactly: the first difference comes
within seconds.

## Drawing

`i_simplefont:simplefont` draws text and `i_lines2d:lines2d` draws lines, both in screen pixels. They work only while
the engine draws a frame. The `render` message of `i_cursor:cursor` is such a moment, late in the frame. The font has
two sizes: `draw_string` takes the nearer one and scales it.

## What a side sees

`i_visman:visman` holds a record for each unit: how well the player's side sees it, and the place of its last mark.
`unit_spotted` reads it. `i_gamespec:gamespec` holds the battle area, and `i_landbase:landbase` gives the height of the
ground. North is +z.

## Camera

`i_gamecam:gamecam` is the camera. Its free mode has a position, a yaw and a pitch, and the game keeps the eye a set
height above the ground. `camera_set` writes all four before the camera's own `tick`. The vertical field of view is
one float, and the game leaves a new value alone: `camera_fov` zooms with it.

At the end of its `tick` the game moves the eye out of units and walls and smooths its height. For a camera inside a tank
that is 3 m. The loader skips that step for a camera that a mod sets.

## Data files

| File                          | Format                                                                     | Tool                         |
|-------------------------------|----------------------------------------------------------------------------|------------------------------|
| `*.flatdata`                  | A pack: `AZP3`, a file count, then a table of 0x80 bytes a file at the end | `gtdata ls`, `gtdata unpack` |
| `*.cfgpack`, configs in packs | A compiled config: `AZCF`, sections of named values or table rows          | `gtdata config`              |
| `*.codelib`                   | Windows DLLs                                                               | `gtre decompile`             |

`gtdata` reads text as code page 1251.

## Steel Armor

Steel Armor: Blaze of War runs an older build of the same engine, in 32 bits. The mod API is the same there. These
things differ for a mod that reaches past the API, and for work on the loader:

- The loader is `x3daudio1_7.dll`, because the game does not import `dinput8.dll`.
- The libraries are in `bin/rel/x86`. The units are in `basic_physic`, not in `adv_physic`. The controls of the tank are
  in `adv_tnksim`. There is no `adv_interf`: its classes are in `adv_game`.
- An array has its count at +8. A field has another offset than in `build.h`: they are in `build32.h`, where `none`
  marks what this engine does not have.
- Virtual functions are `__thiscall`. Other functions take their arguments in any register, as the compiler chose.
  `loader/call32.h` calls and hooks such functions, and `loader/inner.cpp` holds each of them once for both engines.
- The game leaves the work of one man to the player. `human.vt[0x390]` tells who he is, and the field 0x8a8 of the
  vehicle holds the number of the gun that he moves. The crew does not touch that gun. The loader hides him from the
  crew code while a mod has the vehicle.
- The camera has a mode at `gamecam+0x370`: from 2 on, a place of the crew has the view. `cocpits.vt[0x1c0]` switches
  to the view from outside.
- Most parts of a vehicle keep no damage value. A hit changes the vehicle at once, so a repair needs the old numbers.
  The loader copies them before the first hit.

`GT_APP=286280 tools/gtctl run` starts a mission of the game: it has no saved battle. `GT_IMAGE` picks another mission.

## A new game build

A new build needs no new release as long as the log says `0 places not found`. The map ages with each update, because the code
moves away from it. To make it fresh, with `FOLDER` as `bin/rel/x64` of the new build:

```sh
alias gtmap='uv run --with iced-x86 --with numpy tools/gtmap'
gtmap show FOLDER                  # each place: the old number, the new one, the votes for and against
gtmap move FOLDER                  # write the new numbers into loader/build.h
gtmap build FOLDER --older OLD     # make the map again; it prefers code that did not change since OLD
```

`move` writes nothing when a place is not found. Find that one by hand:

1. Decompile the library: `tools/gtre decompile adv_physic`. It needs Ghidra.
2. `tools/gtre fn LIBRARY /REGEX` finds a function by a string or a constant that it uses.
3. Put the number into `build.h`. Check it in the running game before any code writes to it: `read` the field and compare it
   with what the screen shows.

Then run `tests/loader` and the battle test of each mod. They need a saved quick battle.

A new place gets a `PLACE` line in `build.h`. `tools/gtmap/engine.py` says what the names mean: which object a field belongs
to, where a pointer goes, which arguments a function has. `gtmap build` lists the places that no code tells about.

The decompiled listings are made from the game's files. They stay in `~/.cache/graviteam-tactics-modkit`, outside
the repository.
