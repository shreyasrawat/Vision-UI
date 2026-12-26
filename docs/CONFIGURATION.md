# Configuration

Your robot is described in [`src/main.cpp`](https://github.com/shreyasrawat/Vision-UI/blob/main/src/main.cpp). Rebuild and upload after any
change. Ports ship as `0` (unset). Measurements and PID values come from the original
robot, so replace them with yours. [HARDWARE_COMPATIBILITY.md](HARDWARE_COMPATIBILITY.md)
has examples for other robot shapes.

## Name

`ROBOT_NAME` is printed to the PROS terminal at startup. It is not shown on the Brain.

## Sensors

| Setting | Shipped | Device object |
|---|---|---|
| `HAS_IMU` | true | `imu` |
| `HAS_VERTICAL_WHEEL` | true | `vertical` |
| `HAS_SECOND_VERTICAL_WHEEL` | false | `vertical2` |
| `HAS_HORIZONTAL_WHEEL` | false | `horizontal` |
| `HAS_SECOND_HORIZONTAL_WHEEL` | false | `horizontal2` |

Set the flag, then set that device's port. Devices whose flag is `false` are ignored.

Each wheel also has a `lemlib::TrackingWheel` line with its wheel size (`NEW_325`, 3.25 in)
and offset from the robot's centre in inches (`0`). Change both to match your build. With
two wheels in the same direction the offsets must differ.

## Drive motors

```cpp
constexpr pros::MotorGearset DRIVE_CARTRIDGE = pros::MotorGearset::blue;
pros::MotorGroup leftMotors({0, 0, 0}, DRIVE_CARTRIDGE);
pros::MotorGroup rightMotors({0, 0, 0}, DRIVE_CARTRIDGE);
```

List one port per motor, up to 8 per side. A negative port reverses that motor. Cartridges:
`red` 100 rpm, `green` 200 rpm, `blue` 600 rpm.

## Drivetrain

`lemlib::Drivetrain drivetrain`: track width 11 in, `NEW_275` wheels, 450 rpm at the
wheel, horizontal drift 2 (LemLib's suggestion for all-omni drives). Set your own track
width, wheel size and rpm after external gearing.

## Mechanisms

Everything besides the drivetrain goes in the `mechanisms` list.

```cpp
pros::adi::Pneumatics claw(0, false);   // port letter, starts retracted
pros::MotorGroup liftMotors({0, 0}, pros::MotorGearset::blue);

const std::vector<robot::Mechanism> mechanisms = {
    robot::pistonMechanism("claw", claw, pros::E_CONTROLLER_DIGITAL_L1,
                           pros::E_CONTROLLER_DIGITAL_L2),   // retract, extend
    robot::motorMechanism("Lift", liftMotors, pros::E_CONTROLLER_DIGITAL_R1,
                          pros::E_CONTROLLER_DIGITAL_R2),    // forward, reverse
};
```

- A motor mechanism takes an optional power after the buttons (default 127).
- Leave the buttons out for a mechanism that only autonomous uses.
- Names are used by autonomous steps, so keep them unique. Motor mechanism names also
  appear on the STATS page; keep them to about 7 characters.
- Delete the entries you don't have. An empty list is fine.
- A piston that toggles on one button, or two mechanisms that interlock, need your own
  code in [`src/controls.cpp`](https://github.com/shreyasrawat/Vision-UI/blob/main/src/controls.cpp).

## Buttons already in use

| Input | Used by |
|---|---|
| Left stick up/down, right stick left/right | driving |
| A | runs the selected autonomous (ignored while the PID tuner is on) |
| arrows, L1, R1, A, B, X, Y | the PID tuner, while it is on ([PID_TUNING.md](PID_TUNING.md)) |

**A also runs the autonomous during a match.** Remove those lines in `src/controls.cpp` if
you do not want that. While the tuner is on, mechanisms on L1 and R1 still move.

## PID

| Setting | `lateralPID` (driving) | `angularPID` (turning) |
|---|---|---|
| kP / kI / kD | 5 / 0 / 4 | 7.9 / 0 / 35 |
| anti windup | 0 | 0 |
| small error range / timeout | 0 / 0 ms | 0.1 degrees / 1000 ms |
| large error range / timeout | 0 / 0 | 0 / 0 |
| slew | 0 | 0 |

An error range of 0 turns that early exit off in practice, so a move can run until its
timeout.

## Joystick curves

`throttleCurve` (deadband 3, minimum output 20, gain 1.02) and `steerCurve` (5, 10, 1.02)
affect driver control only.
