# Direct Control

Direct Control gives you one vehicle or one soldier of your side. You drive the vehicle and aim its gun, and its
crew does the rest: the driver shifts gears and the loader loads. A soldier goes where you send him and fires where
you aim.

## Controls

1. Select a vehicle or a soldier on foot in a battle.
2. Press `\` (backslash). The camera goes behind it.
3. Press `\` again to give it back. The game's AI has it again within a second, and a crew continues with its orders.

| Key                | Vehicle                                           | Soldier                            |
|--------------------|---------------------------------------------------|------------------------------------|
| `W` `S`            | Forward, reverse                                  | Go where the camera looks, or back |
| `A` `D`            | Turn. Without `W` or `S` it turns on the spot     | Go left, right                     |
| `Space`            | Brake                                             |                                    |
| `Shift`            |                                                   | Run while it is held               |
| `C`                |                                                   | Lie down, stand up                 |
| Mouse              | Turn the camera. The turret and the gun follow it | Turn the camera. He turns with it  |
| Left mouse button  | Fire the main gun                                 | Stop and fire his weapon           |
| Right mouse button | Fire the coaxial machine gun                      |                                    |
| `V`                | Sight view: zoomed in, from the turret            | The same, from his eyes            |
| `R`                | The next type of shell for the main gun           |                                    |

While you have a unit, the game does not get the keys and buttons in the table. All other keys work as usual:
pause, time speed, orders for other units.

## Aiming

The marks in the middle of the screen show where you aim. The line of text shows what you aim with.

- The four ticks are the aim point: the first unit or piece of ground on the line from the camera.
- The gunner lays the gun so that a shell falls on that point. He allows for the drop of the shell type in use.
- The square is where a shell goes if you fire now. Wait until it sits on the ticks after a fast turn.
- The text shows speed, gear, range to the aim point, the shell type in use with its rounds, and `loaded` or
  `loading`. After `R` it also shows the type the crew loads next.
- For a soldier the text shows his weapon and its rounds. `does not obey` means that he is wounded or stunned.

A soldier turns to the aim point while he stays in place. He does not fire while he walks: the left button stops
him first.

## Settings

`modkit/mods/direct-control.ini` holds the keys and the camera. The game reads it at its start.

| Section    | Key                                                                      | Value                                                                                                 |
|------------|--------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------|
| `[keys]`   | `toggle` `forward` `back` `left` `right` `brake` `fire` `fire_secondary` | A [virtual-key code](https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes) in decimal |
| `[keys]`   | `sight` `shell` `run` `prone`                                            | The same                                                                                              |
| `[camera]` | `sensitivity`                                                            | Radians of turn for one count of mouse movement                                                       |
| `[camera]` | `distance` `height`                                                      | Metres behind the vehicle and above it                                                                |
| `[camera]` | `soldier_distance` `soldier_height`                                      | Metres behind a soldier, and the height of his eyes                                                   |
| `[camera]` | `zoom`                                                                   | How many times the sight view magnifies                                                               |

The game binds almost every key. Before you move a control to a new key, make sure the game does not use that key
in a battle.

## Limits

- Tested in one battle: the M4 Sherman, a German tank and a German half-track drive and fight, and a German
  rifleman walks and fires. Wheeled vehicles, machine gunners and aircraft are not tested. Aircraft cannot be taken.
- A gun without an engine can be taken too. It aims and fires, but it does not move.
- A vehicle without a driver does not move. A turret without a gunner does not turn.
- A soldier in a vehicle cannot be taken: take the vehicle. When your soldier mounts one or dies, the mod lets him
  go.
- A soldier fires his first weapon only. He throws no grenades.
- Your soldier does not go to ground under fire as his squad does: he obeys you. A wounded or stunned soldier does
  not obey until he is fit again.
- The aim point treats a unit as a ball, so the ticks can catch a unit a little beside it.
- Units of the other side that your side does not see stay hidden, also from this camera.

## Console

The mod adds one command to the [console](console.md):

```sh
tools/gtctl cmd direct-control take tec_18882221    # take a unit by its name; without a name, the selected one
tools/gtctl cmd direct-control look 0.5 -0.05       # turn the camera: yaw and pitch in radians
tools/gtctl cmd direct-control state                # what the unit does now
tools/gtctl cmd direct-control release
```

`tests/direct-control` plays the saved battle without a window and checks each control.
