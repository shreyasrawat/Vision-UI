# Configuration

All robot setup is in [`src/main.cpp`](../src/main.cpp). Button mapping is in
[`src/controls.cpp`](../src/controls.cpp). Values below are what the repository ships with.
Ports are placeholders; measurements and PID values come from the original robot, so
replace them with yours.

## Ports

| Name | Device |
|---|---|
| `LEFT_FRONT`, `LEFT_MIDDLE`, `LEFT_BACK` | left drive motors |
| `RIGHT_FRONT`, `RIGHT_MIDDLE`, `RIGHT_BACK` | right drive motors |
| `LIFT_A`, `LIFT_B` | lift motors |
| `ODOM_ROTATION` | rotation sensor on the tracking wheel |
| `IMU_PORT` | inertial sensor |
| `CLAW_PISTON` | three-wire port letter, `'A'` to `'H'` |

Smart ports are 1 to 21. A negative motor port reverses that motor.

## Motor groups

| Group | Cartridge in code | Notes |
|---|---|---|
| `leftMotors` | blue (600 rpm) | the screen shows up to 3 per side |
| `rightMotors` | blue | |
| `liftMotors` | blue | the screen shows up to 6 |

To run without a lift, remove `&liftMotors` from the `robot::startInterface` call, and
remove the R1/R2 lines in `src/controls.cpp`.

## Pneumatics

`claw` starts retracted. **L1** retracts it and **L2** extends it.

## Drivetrain

`lemlib::Drivetrain drivetrain`:

| Value | Shipped | Meaning |
|---|---|---|
| track width | 11 | inches between left and right wheels |
| wheel | `NEW_275` | 2.75 in omni |
| rpm | 450 | wheel speed after gearing |
| horizontal drift | 2 | LemLib's suggestion for all-omni drives |

## Sensors and tracking wheel

- `vertical` is the rotation sensor and `imu` the inertial sensor.
- `verticalOdom` uses a `NEW_325` (3.25 in) wheel with offset `0` inches from the centre.
  Change both to match your build.
- There is no horizontal tracking wheel. To add one, create a second
  `lemlib::TrackingWheel` and pass it as the third item of `sensors`. The Brain's Odom tab
  only shows the vertical one.

## PID

| Setting | `lateralPID` (driving) | `angularPID` (turning) |
|---|---|---|
| kP | 5 | 7.9 |
| kI | 0 | 0 |
| kD | 4 | 35 |
| anti windup | 0 | 0 |
| small error range | 0 | 0.1 degrees |
| small error timeout | 0 ms | 1000 ms |
| large error range / timeout | 0 / 0 | 0 / 0 |
| slew | 0 | 0 |

An error range of 0 turns that early exit off in practice, so a move can run until its
timeout.

Tune on the **PID** page (see [BRAIN_UI.md](BRAIN_UI.md)). **The tuner does not save
values.** Copy good ones into `src/main.cpp`.

## Joystick curves

`throttleCurve` (deadband 3, minimum output 20, gain 1.02) and `steerCurve` (5, 10, 1.02)
affect driver control only.

## Driver controls

| Input | Action |
|---|---|
| Left stick up/down | drive |
| Right stick left/right | turn |
| L1 / L2 | retract / extend claw |
| R1 / R2 | lift up / down |
| A | run the selected autonomous (ignored while the PID tuner is on) |

**A also runs the autonomous during a match.** Remove those lines in `src/controls.cpp` if
you do not want that.

While the tuner is on, L1 and R1 also change the tuner step, so they still move the claw
and lift.
