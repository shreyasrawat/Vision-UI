# Adapt it to your robot

Work down this list. Everything in steps 1 to 6 is in `src/main.cpp`. After each step,
build with `pros make` to catch typing mistakes early.

## 1. Say which sensors you have

```cpp
constexpr bool HAS_IMU = true;
constexpr bool HAS_VERTICAL_WHEEL = true;
constexpr bool HAS_SECOND_VERTICAL_WHEEL = false;
constexpr bool HAS_HORIZONTAL_WHEEL = false;
constexpr bool HAS_SECOND_HORIZONTAL_WHEEL = false;
```

Set `false` for anything you don't have. Also change `ROBOT_NAME` if you like.

## 2. Enter your ports

```cpp
pros::MotorGroup leftMotors({0, 0, 0}, DRIVE_CARTRIDGE);   // one number per motor
pros::MotorGroup rightMotors({0, 0, 0}, DRIVE_CARTRIDGE);
pros::Rotation vertical(0);
pros::Imu imu(0);
pros::adi::Pneumatics claw(0, false);                      // a letter, 'A' to 'H'
pros::MotorGroup liftMotors({0, 0}, pros::MotorGearset::blue);
```

Every `0` is a placeholder. A negative motor port reverses the motor. Also set
`DRIVE_CARTRIDGE`: `red`, `green` or `blue`.

**Check:** raise the robot, push the left stick forward, and confirm every wheel drives
forward. Flip the sign of any motor that doesn't.

## 3. Measure your drivetrain

In `lemlib::Drivetrain drivetrain`: track width (inches between left and right wheels),
wheel size, wheel rpm after gearing, and horizontal drift (2 for all omnis).

## 4. Describe your tracking wheels

Each `lemlib::TrackingWheel` line takes a wheel size and its offset in inches from the
robot's centre. The shipped offset is `0`; measure yours.

**Check:** open STATS, then Odom. Push the robot forward 24 inches by hand. One of X or Y
should change by about 24, depending on which way the robot faces.

## 5. List your mechanisms and buttons

Edit the `mechanisms` list: delete what you don't have and add what you do.

```cpp
robot::motorMechanism("Intake", intakeMotors, pros::E_CONTROLLER_DIGITAL_X,
                      pros::E_CONTROLLER_DIGITAL_B),
```

Declare `intakeMotors` above the list first. A is taken by the autonomous. See
[Configuration](CONFIGURATION.md#mechanisms).

**Check:** press each button with the robot raised.

## 6. Tune

Tune driving and turning on the [PID page](PID_TUNING.md), then copy the values into
`lateralPID` and `angularPID`. Change `throttleCurve` and `steerCurve` if the joysticks
feel wrong.

## 7. Write your autonomous routines

Replace the two example routines in `src/autons.cpp`. Their coordinates suit the original
robot, so do not run them on yours unchecked. See [Autonomous routines](AUTONOMOUS.md).

## 8. Make it yours

| Change | Where |
|---|---|
| field picture | `override.bmp` on the SD card |
| match picture | `brainscreen.png` on the SD card |
| colours | `src/ui/theme.hpp` |

## Where each thing lives

| To change | File |
|---|---|
| ports, sensors, measurements, PID, mechanisms | `src/main.cpp` |
| how buttons behave, driving style | `src/controls.cpp` |
| autonomous routines | `src/autons.cpp` |
| screens and colours | `src/ui/` |
| PID test distance and angle | `include/pid_tuner.hpp` |
| low battery warning level | `include/ui/model.hpp` |
| motor temperature warning levels | `src/ui/page_diag.cpp` |
