# Vision UI

A Brain screen interface for VEX V5 robots, built on PROS, LemLib and LVGL. You describe
your robot in one file, and the screen shows what that robot has.

- **Autonomous selector** with an animated preview of each route
- **Diagnostics** for drive motors, mechanisms, tracking wheels, IMU and battery
- **PID tuner** with live graphs, run from the controller
- **Dark and Light themes**

## Start here

| You want to | Read |
|---|---|
| put it on your Brain | [Installation](INSTALLATION.md) |
| make it match your robot | [Adapt it to your robot](ADAPTING.md) |
| check it before driving, or before a match | [First checks and match day](CHECKLIST.md) |
| write autonomous routines | [Autonomous routines](AUTONOMOUS.md) |
| tune PID | [PID tuning](PID_TUNING.md) |
| add your own features | [Extending the code](EXTENDING.md) |
| fix a problem | [Troubleshooting](TROUBLESHOOTING.md) |

## Before you rely on it

The code builds for the V5 and its screens have been checked on a PC. It has had limited
or no testing on real robots, so test carefully with the robot raised or in open space. It
supports tank drive only. See [Hardware compatibility](HARDWARE_COMPATIBILITY.md).

The project has no license yet, so no permission to copy, modify or redistribute the code
is granted at this time. See [Maintaining](maintaining.md).
