# Configuration

Your robot is described in [`src/main.cpp`](https://github.com/shreyasrawat/Vision-UI/blob/main/src/main.cpp). Rebuild and upload after any
change. Ports ship as `0` (unset). Measurements are examples and PID values are
LemLib's untuned starting values, so replace them with yours. [HARDWARE_COMPATIBILITY.md](HARDWARE_COMPATIBILITY.md)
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
pros::MotorGroup leftMotors({0, 0}, DRIVE_CARTRIDGE);
pros::MotorGroup rightMotors({0, 0}, DRIVE_CARTRIDGE);
```

List one port per motor, up to 8 per side. A negative port reverses that motor. Cartridges:
`red` 100 rpm, `green` 200 rpm, `blue` 600 rpm.

## Drivetrain

`lemlib::Drivetrain drivetrain`: track width 11 in, `NEW_275` wheels, 450 rpm at the
wheel, horizontal drift 2 (LemLib's suggestion for all-omni drives). Set your own track
width, wheel size and rpm after external gearing.

- **Track width:** inches between the middles of the left and right wheels.
- **Wheel size:** `NEW_275`, `NEW_325`, `NEW_4` (2.75, 3.25, 4 in), or `OLD_4` for older 4 in omnis.
- **Wheel rpm:** cartridge rpm x motor gear teeth / wheel gear teeth.
- **Horizontal drift:** 2 if every drive wheel is an omni, 8 with traction wheels.

| Cartridge | Motor gear | Wheel gear | Wheel rpm |
|---|---|---|---|
| blue (600) | 36 | 48 | 450 |
| blue (600) | 36 | 60 | 360 |
| blue (600) | 48 | 60 | 480 |
| green (200) | direct | direct | 200 |

## Tracking wheel offsets

The offset is the distance in inches from the robot's centre. For vertical wheels, left is
negative and right is positive. For horizontal wheels, behind is negative and in front is
positive. Use 0 for a centred wheel.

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
### Toggle motors

`motorToggle` takes the same arguments as `motorMechanism`, with at least one button. One
press starts the motors and the next press stops them:

```cpp
robot::motorToggle("Intake", intakeMotors, pros::E_CONTROLLER_DIGITAL_X,
                   pros::E_CONTROLLER_DIGITAL_B),   // forward, reverse (optional)
```

Give each toggle its own buttons.

### A STATS tab of its own

Add `.withTab()` to a motor mechanism:

```cpp
robot::motorToggle("Intake", intakeMotors, pros::E_CONTROLLER_DIGITAL_X).withTab(),
```

Up to two mechanisms can have a tab. The others share one tab.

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
| kP / kI / kD | 10 / 0 / 3 | 2 / 0 / 10 |
| anti windup | 3 | 3 |
| small error range / timeout | 1 in / 100 ms | 1 degree / 100 ms |
| large error range / timeout | 3 in / 500 ms | 3 degrees / 500 ms |
| slew | 20 | 0 |

These are untuned. Tune them before relying on a routine ([PID_TUNING.md](PID_TUNING.md)).

## Joystick curves

`throttleCurve` (deadband 3, minimum output 20, gain 1.02) and `steerCurve` (5, 10, 1.02)
affect driver control only.

- **Deadband** (out of 127): raise it if the robot creeps with the sticks released.
- **Minimum output:** raise it if motors hum without moving, lower it if the robot jumps.
- **Gain:** 1 is linear. Higher values make slow movement gentler. Full stick is still full speed.

## Driving style

The shipped style is split arcade: left stick drives, right stick turns. To change it,
replace the `chassis.arcade(leftY, rightX);` line in `src/controls.cpp` and read the sticks
it needs.

| Style | Call | Sticks |
|---|---|---|
| Split arcade (shipped) | `chassis.arcade(leftY, rightX)` | left drives, right turns |
| Left arcade | `chassis.arcade(leftY, leftX)` | left does both |
| Right arcade | `chassis.arcade(rightY, rightX)` | right does both |
| Tank | `chassis.tank(leftY, rightY)` | each stick drives one side |
| Curvature | `chassis.curvature(leftY, rightX)` | right sets how tight the curve is |

The PID tuner stops a test when the left stick's up/down or the right stick's left/right
moves. If your style uses other axes, add them to `largestJoystick` in `src/robot.cpp`, or
stop tests with **B**.

## Brake mode

Optional. Add one line to `initialize()` after `chassis.calibrate()`:

```cpp
chassis.setBrakeMode(pros::E_MOTOR_BRAKE_COAST);
```

| Mode | When the motors stop |
|---|---|
| `E_MOTOR_BRAKE_COAST` | rolls to a stop; easiest on motors |
| `E_MOTOR_BRAKE_BRAKE` | stops quickly |
| `E_MOTOR_BRAKE_HOLD` | stops and resists pushing; heats motors |
