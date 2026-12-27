# Installation

## You need

- A VEX V5 Brain and controller
- The [PROS extension for VS Code](https://pros.cs.purdue.edu/v5/getting-started/index.html),
  which installs the compiler and the `pros` command
- A USB cable, or the controller radio link
- Optional: a microSD card for the field and match pictures

LemLib and LVGL are already included in the repository.

## Set up VS Code and PROS

Do this once per computer.

1. Install [VS Code](https://code.visualstudio.com/).
2. Open the Extensions view, search **PROS** and install the one by sigbots.
3. Click the PROS icon. If it asks to install the PROS tools, accept and wait a few minutes.
4. Restart VS Code.

You also need a USB cable that carries data (some only charge). The code is C++ for PROS;
it does not work in VEXcode or Python.

## Steps

1. Clone the repository:
   ```
   git clone https://github.com/shreyasrawat/Vision-UI.git
   ```
2. Open the folder in VS Code (**File > Open Folder**). Pick the folder that directly contains
   `project.pros`. Keep it out of OneDrive or iCloud folders; syncing can break builds. If you
   downloaded a zip instead, extract it first.
3. Set up your robot in `src/main.cpp`. See [CONFIGURATION.md](CONFIGURATION.md).
4. Open the **PROS Terminal** from the PROS panel, then build:
   ```
   pros make
   ```
5. Connect the Brain and upload:
   ```
   pros mu
   ```
   `pros mu` builds, uploads and opens the serial terminal.

## SD card

Copy these to the **root** of the card, keeping the names.

Format the card as FAT32. Formatting erases it, so back it up first. Turn the Brain off
before inserting it.

| File | Used for | Accepted format | Without it |
|---|---|---|---|
| `sdcard/override.bmp` | field picture on AUTO | square, 24-bit uncompressed BMP, 224 to 1024 px | a drawn tiled field |
| `sdcard/brainscreen.png` | match screen | PNG up to 1024 x 600 and 2 MB | a "MATCH MODE" text page |

The Brain also writes `theme.txt` to the card to remember the chosen theme.

Both pictures are read once at startup. Restart the program after changing the card.

## Run it

1. Unplug the cable and set the robot flat on the ground.
2. Run the program from the Brain or the controller.
3. Do not touch the robot while it says **Calibrating**. Movement ruins turn accuracy.

Upload again after every code change. Then do the [first checks](CHECKLIST.md).

## Add it to an existing PROS project

It needs PROS kernel 4.2.3, LVGL 9.2.0 and LemLib 0.5.6. The [license status](maintaining.md)
applies to copying the code.

1. Back up your project.
2. Copy into the same locations: `src/ui/`, `include/ui/`, `src/robot.cpp`,
   `src/pid_tuner.cpp`, `src/autons.cpp`, `include/robot.hpp`, `include/pid_tuner.hpp`,
   `include/autons.hpp`.
3. Remove your other Brain screen code (`pros::lcd`, another autonomous picker).
4. Include `robot.hpp` and connect these calls, using `src/main.cpp` and `src/controls.cpp`
   as the reference:

| In | Call |
|---|---|
| `initialize()` | `robot::startInterface({...})`, then `chassis.calibrate()` |
| `autonomous()` | `robot::runSelectedAutonomous()` |
| start of `opcontrol()` | `robot::beginDriverControl()` |
| every `opcontrol()` loop | drive only if `!robot::updateTuner()`, then `pros::delay(10)` |

## Get a newer version

1. Keep your old folder. Do not unzip or copy the new one over it.
2. Get the new version.
3. Copy your `src/autons.cpp` into it.
4. Copy your ports, measurements, PID values, mechanisms and driving changes into the new
   `src/main.cpp` and `src/controls.cpp` by hand, since they may have changed.
5. Upload and repeat the [first checks](CHECKLIST.md).

Do not update just before a competition.
