# Vision UI

A Brain screen interface for VEX V5 robots, built on [PROS](https://pros.cs.purdue.edu/)
and [LemLib](https://lemlib.readthedocs.io/). It gives you:

- an **autonomous selector** with an animated preview of each route
- **diagnostics** for motors, sensors and battery
- a **PID tuner** with live graphs, driven from the controller

![Autonomous page](previews/ui_autonomous.png)

For everything on the screens, see [BRAIN_UI.md](BRAIN_UI.md).

## Setup

1. Install the PROS extension for VS Code, then clone and open this project.
2. In `src/main.cpp`, fill in your **ports**. They are all `0` (unset) on purpose.
3. In the same file, enter your track width, wheel size, rpm and tracking wheel.
4. Optional: copy `sdcard/override.bmp` (field picture) and
   `sdcard/brainscreen.png` (match screen) to the root of an SD card.
5. Build and upload with `pros mu`. Keep the robot still while the IMU calibrates.

The code assumes three drive motors per side, two lift motors, a claw piston, one
vertical tracking wheel and an IMU. If your robot differs, edit `src/main.cpp`
(the screen shows up to three motors per drive side).

## Coding an auto

All routines live in [`src/autons.cpp`](src/autons.cpp).

### The field

Positions are in inches, with `(0, 0)` at the centre of the field. The field is
144 x 144, so both axes run from -72 to 72.

```
                 +y  (heading 0)
                  |
  -x (270) -------+------- +x (90)
                  |
                 -y  (180)
```

Headings are in degrees, clockwise, with 0 facing +y.

### 1. List your waypoints

The first waypoint is where the robot **starts**. Set the robot on the field at
that spot, facing the start heading, or every move after it will be off.

```cpp
constexpr Waypoint myWaypoints[] = {
    {0, -60},   // 0: start
    {0, -36},   // 1
    {24, -36},  // 2
};
```

### 2. List your steps

```cpp
constexpr Step mySteps[] = {
    move(1, 1500, 80),         // drive forward to waypoint 1
    turn(90, 1000),            // face +x
    move(2, 1500, 80),         // drive to waypoint 2
    move(1, 1500, 60, false),  // back up to waypoint 1
};
```

| Step | Arguments |
|---|---|
| `move(waypoint, timeoutMs, maxSpeed, forwards)` | waypoint number, time limit in ms, speed 0-127, `false` to reverse (default `true`) |
| `turn(heading, timeoutMs)` | heading to face (not an amount to turn by), time limit in ms |

The timeout is a safety net: if a move can't finish (say the robot hits
something), the auto carries on after that long.

### 3. Add it to the menu

```cpp
constexpr Routine routines[] = {
    // name, waypoints, waypoint count, start heading, steps, step count
    {"MY AUTO", myWaypoints, 3, 0, mySteps, 4},
};
```

The two counts must match your lists. The menu holds up to 4 routines, each with
up to 24 waypoints and 48 steps. Short names fit best.

### 4. Preview, then test

Open the **AUTO** page and tap your routine. The animation shows the order and
targets of your steps. It draws straight lines and is not a physics simulation,
so always test on the field, at low speed first. To run it without a
competition switch, press **A** in driver control.

### If the robot misses

| Symptom | Check |
|---|---|
| Drives the wrong way | motor port signs |
| Distances are wrong | tracking wheel size, and that its reading goes up when pushed forward |
| Turns are wrong | IMU port, and keep still during calibration |
| Overshoots or wobbles | tune PID on the **PID** page, then copy the values into `src/main.cpp` |
| Stops short | raise the timeout, or tune PID |

### Limitations

Routines can only drive and turn. To move the claw or lift during auto you need
to add a new `StepType` in `include/autons.hpp`, handle it in `runSelected` in
`src/autons.cpp`, and teach the preview about it in `src/ui/`.

## Where things are

| File | Contents |
|---|---|
| `src/main.cpp` | ports, robot measurements, PID values, driver controls |
| `src/autons.cpp` | your autonomous routines |
| `src/ui/` | the screen pages |
| `src/pid_tuner.cpp` | PID tuner logic |
| `src/robot.cpp` | connects your hardware to the screen |
