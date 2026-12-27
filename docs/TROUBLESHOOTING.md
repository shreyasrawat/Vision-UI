# Troubleshooting

## Build and upload

| Problem | Fix |
|---|---|
| `multiple definition of _binary_static_example_txt_size` | delete the `static/` folder (applying the LemLib template adds it back) |
| `Cannot create temporary file in C:\WINDOWS\` | build from the PROS terminal, or set `TMP` and `TEMP` to a writable folder |
| `pros` not found | use the PROS terminal inside VS Code |
| Build fails with a compile error | read the first error; it names the file and line, often a missing comma, semicolon or bracket |
| Files or commands not found | open the folder that directly contains `project.pros`, then restart VS Code |
| Brain not found on upload | try another cable or port, check the Brain is on, close VEXcode |
| Builds but nothing changes | upload with `pros mu` and run the new program on the Brain |
| `Too many waypoints in one routine` (or steps, routines) | see the limits in [AUTONOMOUS.md](AUTONOMOUS.md) |

## Brain screen

| Problem | Check |
|---|---|
| "No SD field image" | card inserted, `override.bmp` at the root, format in [INSTALLATION.md](INSTALLATION.md) |
| "No SD match image" | `brainscreen.png` at the root, within the size limits |
| Motor card says "Unplugged" | port number and cable; all ports ship as `0` |
| "No IMU" but the robot has none | set `HAS_IMU` to `false` |
| A motor is missing from STATS | it must be in `leftMotors`, `rightMotors` or a motor mechanism; tabs marked `1/2` have more pages |
| PID tuner will not start | unplug field control |
| Controller shows `SENSOR!` | the Brain message names the sensor; unplugged, or `HAS_...` set for one you don't have |
| Test says "Approx." | expected without that sensor, see [PID_TUNING.md](PID_TUNING.md) |

## Driving and autonomous

| Problem | Check |
|---|---|
| Drives the wrong way | motor port signs |
| Spins when pushed forward | one side is reversed; flip the signs on that whole side |
| Slow or motors hot | one motor may be fighting the others; check each wheel off the ground |
| Creeps with sticks released | raise the curve deadband ([Configuration](CONFIGURATION.md#joystick-curves)) |
| Stuck on "Calibrating" | keep the robot still; if it never ends, replug the IMU and restart the program |
| "No remote" | turn the controller on and pair it |
| Different result every run | loose tracking wheel, low battery, or a different start spot |
| Distances are wrong | tracking wheel size, and that its reading goes up when pushed forward |
| Turns are wrong | IMU port; keep the robot still during calibration |
| Overshoots or wobbles | tune PID, then copy values into `src/main.cpp` |
| Stops short | raise the step timeout, or tune PID |
| Waits a long time between steps | tune PID, or widen the exit ranges in `lateralPID` / `angularPID` |

## Still stuck

Open a [GitHub issue](https://github.com/shreyasrawat/Vision-UI/issues) with what you did,
what happened and the first error message.
