# Autonomous routines

Routines live in [`src/autons.cpp`](https://github.com/shreyasrawat/Vision-UI/blob/main/src/autons.cpp). The robot and the Brain preview read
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

One field tile is 24 inches.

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

### Testing on the field

- Clear the area and keep a hand on the controller. Ending the program stops the robot.
- Put the robot's centre on waypoint 0, facing the start heading. A 1 inch error here stays.
- Start with speeds around 40 to 60 and raise them gradually.
- Fix the first step that goes wrong before looking at later ones.
- Turn to face a waypoint before driving to it.
- Check the whole routine fits in the autonomous period, then run it 5 times in a row.

In a match, the routine last tapped on the Brain runs. After a program restart it is the
first one in `routines[]`.

## Mechanism steps

```cpp
constexpr Step mySteps[] = {
    move(1, 1500, 80),
    mechanism("Lift", 127, 500),  // run the lift, wait 500 ms
    mechanism("Lift", 0),         // stop it
    mechanism("claw", 1),         // extend the claw
    turn(90, 1000),
};
```

`mechanism(name, power, pauseMs)` waits for the move before it to finish. Motors take -127
to 127; pistons extend for any positive number and retract for 0. The name must match one
in `src/main.cpp`; an unknown name is skipped with a message in the PROS terminal.

A motor keeps running until another step stops it, so stop it before the routine ends.

## How it fits together

`autons.cpp` holds data (waypoints and steps) and `runSelected`, which turns each step into
a LemLib call. The preview in `src/ui/path_preview.hpp` reads the same data. The Brain menu
selects a routine by its position in `routines[]`.

The coordinate convention (centre origin, clockwise headings) is LemLib's and the preview
assumes it. To mirror a route for the other side, write a second set of waypoints.

## Adding another kind of step

1. Add a value to `StepType` in `include/autons.hpp`, plus any fields it needs in `Step`.
2. Add a builder function next to `move()` in `src/autons.cpp` and handle it in
   `runSelected`.
3. Handle it in `src/ui/path_preview.hpp` and `src/ui/page_auton.cpp`. Both treat a step
   that is not a turn or a mechanism as a move.

## Writing LemLib code directly

For moves the steps do not cover, replace `robot::runSelectedAutonomous();` inside
`autonomous()` in `src/controls.cpp` with LemLib calls. These do not show on **AUTO**, the
Brain buttons do not change them, and **A** still runs the routine selected on the Brain.

| Call | Does |
|---|---|
| `chassis.setPose(0, -60, 0)` | set x, y and heading; do this first |
| `chassis.moveToPoint(24, -36, 1500)` | drive to a point, 1.5 s limit |
| `chassis.moveToPose(24, 24, 90, 3000)` | curve to a point, ending at heading 90 |
| `chassis.turnToHeading(90, 1000)` | turn in place to a heading |
| `chassis.turnToPoint(24, 24, 1000)` | turn to face a point |
| `chassis.swingToHeading(45, lemlib::DriveSide::LEFT, 1000)` | turn with the left side locked |
| `chassis.follow(path_txt, 10, 4000)` | follow a path from [path.jerryio.com](https://path.jerryio.com/) |
| `chassis.waitUntil(12)` | wait until 12 inches (or degrees) are covered |
| `chassis.waitUntilDone()` | wait for the move to finish |

`follow` needs the path file in a `static/` folder and `ASSET(path_txt);` at the top of the
file. See the [LemLib tutorials](https://lemlib.readthedocs.io/en/stable/).

Move options go in braces as the last argument, in this order:

| Option | Meaning |
|---|---|
| `.forwards = false` | drive backwards |
| `.lead = 0.4` | `moveToPose` only, 0 to 1 (default 0.6); larger makes a wider curve |
| `.maxSpeed = 80` | up to 127 |
| `.minSpeed = 40` | do not slow below this, for chaining moves |
| `.earlyExitRange = 4` | continue this many inches early; use with `minSpeed` |

Moves run in the background, so a mechanism can run during a drive:

```cpp
extern pros::MotorGroup liftMotors;  // defined in src/main.cpp

void autonomous() {
    chassis.setPose(0, -60, 0);
    chassis.moveToPoint(0, -36, 1500);
    chassis.waitUntil(12);
    liftMotors.move(127);
    chassis.waitUntilDone();
    liftMotors.move(0);
    chassis.turnToHeading(90, 1000);
    chassis.waitUntilDone();
}
```
