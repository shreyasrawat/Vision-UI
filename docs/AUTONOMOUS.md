# Autonomous routines

Routines live in [`src/autons.cpp`](../src/autons.cpp). The robot and the Brain preview read
the same data.

## The field

Positions are inches, `(0, 0)` at the field centre, both axes -72 to 72. Headings are
degrees, clockwise.

```
                 +y  (heading 0)
                  |
  -x (270) -------+------- +x (90)
                  |
                 -y  (180)
```

## 1. List waypoints

Waypoint 0 is where the robot **starts**. Place the robot there, facing the start heading,
or every later move will be off.

```cpp
constexpr Waypoint myWaypoints[] = {
    {0, -60},   // 0: start
    {0, -36},   // 1
    {24, -36},  // 2
};
```

## 2. List steps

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
| `move(waypoint, timeoutMs, maxSpeed, forwards)` | waypoint number, time limit, speed 0 to 127, `false` to reverse (default `true`) |
| `turn(heading, timeoutMs)` | heading to face (not an amount to turn by), time limit |

A waypoint number must exist in the list. This is not checked.

## 3. Add it to the menu

```cpp
constexpr Routine routines[] = {
    // name, waypoints, start heading, steps
    makeRoutine("MY AUTO", myWaypoints, 0, mySteps),
};
```

Limits: 4 routines, 24 waypoints and 48 steps each. Going over stops the build with a
message. Short names fit best.

## 4. Preview, then test

Open **AUTO** and tap the routine. The animation draws straight lines between targets and
is not a physics simulation. Test on the field at low speed. Without a competition switch,
press **A** in driver control.

## Adding a new kind of step

Routines only drive and turn. To move the claw or lift during autonomous:

1. Add a value to `StepType` in `include/autons.hpp`, plus any fields it needs in `Step`.
2. Add a builder function next to `move()` and `turn()` in `src/autons.cpp`.
3. Handle it in `runSelected` in `src/autons.cpp`. It needs access to the device, for
   example by including `devices.hpp`.
4. Teach the preview about it in `src/ui/path_preview.hpp` and `src/ui/page_auton.cpp`.
   Both treat any step that is not a turn as a move.
