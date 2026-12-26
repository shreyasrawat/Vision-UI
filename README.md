# Vision UI

A Brain screen interface for VEX V5 robots, built with [PROS](https://pros.cs.purdue.edu/),
[LemLib](https://lemlib.readthedocs.io/) and [LVGL](https://lvgl.io/). It is designed so that
another team can adapt it to its own robot.

**Documentation:** [vision-ui.readthedocs.io](https://vision-ui.readthedocs.io/en/latest/)

![Autonomous selector](docs/images/ui_autonomous.png)

## Features

- **Autonomous selector** with an animated preview of each route on a field picture.
- **Diagnostics** for drive motors, lift motors, tracking wheel, IMU, battery and controller.
- **PID tuner** with live response graphs, run from the controller.
- **Dark and Light themes**, remembered on the SD card.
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
3. In [`src/main.cpp`](src/main.cpp), describe your robot: ports, sensors, mechanisms
   and measurements.
   All ports are `0` (unset) on purpose.
4. Optional: copy `sdcard/override.bmp` and `sdcard/brainscreen.png` to the root of an SD card.
5. Connect the Brain and run `pros mu`. Keep the robot still while the IMU calibrates.

Full steps are in [docs/INSTALLATION.md](docs/INSTALLATION.md).

## Hardware

You describe your robot in `src/main.cpp`; the screen adapts to it.

- Tank drive with 1 to 8 motors per side, any cartridge
- Optional IMU and up to four tracking wheels
- Any number of motor or piston mechanisms (STATS shows up to 12 mechanism motors)

The shipped example has three motors per side, a two-motor lift, a claw piston, one vertical
tracking wheel and an IMU. Holonomic drives are not supported. See
[docs/HARDWARE_COMPATIBILITY.md](docs/HARDWARE_COMPATIBILITY.md) for what is tested.

## Documentation

| Guide | Contents |
|---|---|
| [Installation](docs/INSTALLATION.md) | toolchain, build, upload, SD card |
| [Configuration](docs/CONFIGURATION.md) | ports, drivetrain, sensors, mechanisms |
| [Hardware compatibility](docs/HARDWARE_COMPATIBILITY.md) | supported robots, examples |
| [PID tuning](docs/PID_TUNING.md) | tests, sensor needs, reading results |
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

## Third-party tools

| Tool | Used for | License |
|---|---|---|
| [PROS kernel](https://github.com/purduesigbots/pros) ([docs](https://pros.cs.purdue.edu/)) | robot operating layer; includes FreeRTOS | MPL 2.0 |
| [PROS CLI](https://github.com/purduesigbots/pros-cli) | build and upload | see repository |
| [LemLib](https://github.com/LemLib/LemLib) | odometry and motion | MIT |
| [LVGL](https://github.com/lvgl/lvgl), packaged by [liblvgl](https://github.com/purduesigbots/liblvgl) | Brain screen graphics | MIT |
| [{fmt}](https://github.com/fmtlib/fmt) | text formatting, used by LemLib | MIT |
| [LodePNG](https://lodev.org/lodepng/) | decodes the match picture (bundled with LVGL) | zlib |
| [Montserrat](https://github.com/JulietaUla/Montserrat) | Brain screen font (bundled with LVGL) | SIL OFL 1.1 |
| [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) | compiler, installed with PROS | see Arm's site |
| [Visual Studio Code](https://code.visualstudio.com/) | recommended editor | see site |
