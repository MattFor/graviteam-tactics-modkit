# Direct Control

Direct Control gives you one vehicle of your side. You drive it and aim its gun. Its crew does the rest: the driver
shifts gears and the loader loads.

## Controls

1. Select a vehicle in a battle.
2. Press `\` (backslash). The camera goes behind the vehicle.
3. Press `\` again to give the vehicle back to its crew. The crew continues with its orders.

| Key                | Action                                                 |
|--------------------|--------------------------------------------------------|
| `W` `S`            | Forward, reverse                                       |
| `A` `D`            | Turn. Without `W` or `S` the vehicle turns on the spot |
| `Space`            | Brake                                                  |
| Mouse              | Turn the camera. The turret and the gun follow it      |
| Left mouse button  | Fire the main gun                                      |
| Right mouse button | Fire the coaxial machine gun                           |

The mouse pointer stays in the middle of the screen. It marks the point on the ground that the gunner aims at. The
gunner sets the sight for the range to that point, so aim at the ground at the foot of the target.

While you have a vehicle, the game does not get the keys and buttons in the table. All other keys work as usual:
pause, time speed, orders for other units.

## Settings

`modkit/mods/direct-control.ini` holds the keys and the camera. The game reads it at its start.

| Section    | Key                                                                      | Value                                                                                                 |
|------------|--------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------|
| `[keys]`   | `toggle` `forward` `back` `left` `right` `brake` `fire` `fire_secondary` | A [virtual-key code](https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes) in decimal |
| `[camera]` | `sensitivity`                                                            | Radians of turn for one count of mouse movement                                                       |
| `[camera]` | `distance` `height`                                                      | Metres behind the vehicle and above it                                                                |

The game binds almost every key. Before you move a control to a new key, make sure the game does not use that key
in a battle.

## Limits

- Tested with the M4 Sherman only. Other tanks and wheeled vehicles use the same code but are not tested.
- Vehicles only. Soldiers on foot, towed guns and aircraft cannot be taken.
- There is no gun sight view and no choice of shell. The crew loads the shell type it fired last, or the first type
  that has rounds left.
- A vehicle without a driver does not move. A turret without a gunner does not turn.
- The gun fires along the gunner's own aim. He needs a moment to lay the gun after a fast turn of the camera.

## Console

The mod adds one command to the [console](console.md):

```sh
tools/gtctl cmd direct-control take tec_18882221    # take a vehicle by its name; without a name, the selected one
tools/gtctl cmd direct-control state                # what the vehicle does now
tools/gtctl cmd direct-control release
```

`tests/direct-control` plays the saved battle without a window and checks each control.
