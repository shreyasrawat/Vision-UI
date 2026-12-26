# Hardware compatibility

"Builds" means the configuration was compiled for the V5. "Screen checked" means the Brain
pages were rendered on a PC with made-up readings. **Neither means it was driven on a
robot.** Please report results from real robots.

## Supported

| Feature | Limit | Status |
|---|---|---|
| Differential (tank) drive | 1 to 8 motors per side | builds; screen checked with 2, 3, 5 |
| Cartridges red, green, blue | | configuration only |
| IMU | 0 or 1 | builds and screen checked with and without |
| Tracking wheels on rotation sensors | up to 2 vertical, 2 horizontal | builds; screen checked with 0, 1, 4 |
| Motor mechanisms | 12 motors in total on STATS | builds; screen checked with 0, 2, 8 |
| Pneumatic mechanisms | three-wire ports | builds; no screen display |

## Not supported

- Mecanum, X-drive, H-drive and other holonomic drives. LemLib's chassis drives tank only.
- Tracking wheels on three-wire or optical encoders are not wired into the STATS page or
  the tuner's sensor check. LemLib accepts them, so you can add them, but that is untested.
- Other sensors (distance, optical, limit switches) have no screen display.
- Three-wire expander pneumatics have no helper here.

## Screen behaviour

- More than 3 motors per side, or more than 6 mechanism motors: the tab shows `1/2`. Tap
  the open tab again for the next page. Alerts and the summary line cover all motors.
- With all four tracking wheels, the Odom tab has room for three cards. The summary line
  and alerts still cover the fourth.
- The Lift tab takes the name of your motor mechanism, or "Motors" if you have several.

## Examples

**Simple drive: two motors per side, no sensors, no mechanisms**

```cpp
constexpr bool HAS_IMU = false;
constexpr bool HAS_VERTICAL_WHEEL = false;
pros::MotorGroup leftMotors({1, 2}, pros::MotorGearset::green);
pros::MotorGroup rightMotors({-3, -4}, pros::MotorGearset::green);
const std::vector<robot::Mechanism> mechanisms = {};
```

Distance and heading then come from the drive motors. Expect drift.

**IMU and two tracking wheels**

```cpp
constexpr bool HAS_IMU = true;
constexpr bool HAS_VERTICAL_WHEEL = true;
constexpr bool HAS_HORIZONTAL_WHEEL = true;
```

**An intake added to the shipped mechanisms**

```cpp
pros::MotorGroup intakeMotors({11}, pros::MotorGearset::blue);
// inside mechanisms:
robot::motorMechanism("Intake", intakeMotors, pros::E_CONTROLLER_DIGITAL_X,
                      pros::E_CONTROLLER_DIGITAL_B),
```
