# Brain screen and PID tuner

Swipe up or down on the Brain, or tap the rail on the right.

## Match mode
During **driver control** with field control (or a competition switch) connected, the Brain
shows a static picture: copy `sdcard/brainscreen.png` to the root of the SD card (PNG up to
1024 x 600, scaled to fit). Without it a "MATCH MODE" text page is shown. Animations,
diagnostics readings and graph updates are paused, and the screen ignores touches.

The full interface stays up during autonomous (open AUTO to show the path, which holds still
while the robot runs) and returns when the robot is disabled. Check STATS before driver
control. Practice runs without field control keep the full interface.

## AUTO: autonomous selector
- Tap a routine to select it. The selection is locked while autonomous runs.
- The preview shows the planned targets: blue = forward, pale grey = reverse, violet = turn.
  It is an illustration, not a physics simulation.
- Buttons: restart, play/pause, next step (useful when explaining a route to another team).
- Field picture: copy `sdcard/override.bmp` to the root of the SD card.
  Without it a plain tiled field is drawn.

## STATS: diagnostics
The top of each page shows the battery charge, or what needs attention first: IMU missing
or calibrating, controller disconnected, or low battery. A motor card shows an arrow and
degrees beside its port when its temperature has moved 5 °C within about two minutes, and
the battery card shows charge used over the last five minutes.

Tap a tab along the top. Every reading uses the same card.

| Tab | Shows |
|---|---|
| Drive | temperature, current and speed of each drive motor |
| Lift | the same for lift motors, once configured (below) |
| Odom | X, Y, heading, both tracking-wheel rotation sensors |
| IMU | status, heading, total rotation, pitch, roll |
| Battery | robot charge, temperature, voltage; controller link and charge |

- Temperatures: green below 45 °C, amber from 45 °C, red from 55 °C (motors start
  limiting themselves). Unplugged devices are red.
- A dot on a tab shows which one needs attention. The dot on the rail repeats it
  on every page.
- **Lift motors** are not set up yet. Declare a motor group in `src/main.cpp`
  (up to 6 motors) and pass its address as the last item given to
  `robot::startInterface`, after `angularPID`:
  `pros::MotorGroup liftMotors({10, 11});` and `..., angularPID, &liftMotors});`

## PID: graphs and tuning
Tap **Start tuner** on the Brain. It is unavailable while field control is connected.

| Controller | Action |
|---|---|
| Up / Down | choose kP, kI or kD |
| Left / Right | decrease / increase (hold to repeat) |
| L1 / R1 | smaller / larger step (0.001 to 10) |
| X | switch between DRIVE and TURN |
| Y | restore the values written in the code |
| A | run a test |
| B, or move a joystick | stop the test |

- A DRIVE test moves **24 in**; a TURN test rotates **90°**. After each completed test
  the next one goes the opposite way, so leave clear space in front of the robot for the first drive test.
- The graph shows the response, the target and the previous run, with overshoot,
  settle time (within 1 in or 2°) and final error. The shaded strip is the settle band, the dashed vertical line is when
  the latest run settled, and each metric shows how it changed from the previous run.
- **Tuned values are not saved.** They apply until the program restarts (including to
  autonomous runs in that session). Copy good values into `lateralPID` / `angularPID`
  in `src/main.cpp`.

## Adding or changing a routine
Edit `src/autons.cpp`. The autonomous runner and Brain preview use the same
coordinates and steps from this file.

## Code layout
| File | Contents |
|---|---|
| `src/ui/` | the three screen pages (LVGL) |
| `src/autons.cpp` | autonomous routines, coordinates and LemLib commands |
| `src/pid_tuner.cpp` | tuner controls, recording and metrics |
| `src/robot.cpp` | connects hardware to the screen and tuner; dispatches autonomous |

Only change screen widgets from LVGL timers or event callbacks: `lv_lock` does
nothing in this PROS build.
