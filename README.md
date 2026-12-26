# Vision UI

A Brain screen interface for VEX V5 robots, built with [PROS](https://pros.cs.purdue.edu/),
[LemLib](https://lemlib.readthedocs.io/) and [LVGL](https://lvgl.io/). It is designed so that
another team can adapt it to its own robot.

![Autonomous selector](docs/images/ui_autonomous.png)

## Features

- **Autonomous selector** with an animated preview of each route on a field picture.
- **Diagnostics** for drive motors, lift motors, tracking wheel, IMU, battery and controller.
- **PID tuner** with live response graphs, run from the controller.
- **Match mode**: a static picture during driver control with field control connected.

| Diagnostics | PID Lab |
|---|---|
| ![Drive diagnostics](docs/images/ui_diag_drive.png) | ![PID tuner](docs/images/ui_pid_lab.png) |

## Technology

| Part | Version | Used for |
|---|---|---|
| C++ on PROS kernel | 4.2.3 | robot program |
| LemLib | 0.5.6 | odometry and motion |
| LVGL (liblvgl) | 9.2.0 | Brain screen |

## Quick start

1. Install the [PROS extension for VS Code](https://pros.cs.purdue.edu/v5/getting-started/index.html).
2. Clone this repository and open the folder.
3. In [`src/main.cpp`](src/main.cpp), fill in your ports and robot measurements.
   All ports are `0` (unset) on purpose.
4. Optional: copy `sdcard/override.bmp` and `sdcard/brainscreen.png` to the root of an SD card.
5. Connect the Brain and run `pros mu`. Keep the robot still while the IMU calibrates.

Full steps are in [docs/INSTALLATION.md](docs/INSTALLATION.md).

## Hardware

The code expects the following. [docs/CONFIGURATION.md](docs/CONFIGURATION.md) explains how to change it.

- Three drive motors per side
- Two lift motors
- One claw piston on a three-wire port
- One vertical tracking wheel on a rotation sensor
- One inertial sensor (IMU)

## Documentation

| Guide | Contents |
|---|---|
| [Installation](docs/INSTALLATION.md) | toolchain, build, upload, SD card |
| [Configuration](docs/CONFIGURATION.md) | ports, drivetrain, sensors, PID |
| [Brain screen](docs/BRAIN_UI.md) | how to use each page |
| [Autonomous](docs/AUTONOMOUS.md) | writing routines |
| [UI customization](docs/UI_CUSTOMIZATION.md) | pictures, colours, layout |
| [Architecture](docs/ARCHITECTURE.md) | how the code fits together |
| [Troubleshooting](docs/TROUBLESHOOTING.md) | common problems |
| [Maintaining](docs/maintaining.md) | license status and release checks |

## Contributing

Bug reports, feature requests and pull requests are welcome. Read
[CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md) first.

## License

Vision UI does not have a license yet, so no permission to copy, modify or redistribute the
code is granted at this time. The maintainers are choosing one; see
[docs/maintaining.md](docs/maintaining.md).

Third-party software, models and fonts keep their own licenses.
