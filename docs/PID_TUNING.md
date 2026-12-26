# PID tuning

Tuning runs from the **PID** page and the controller. It is unavailable while field control
is connected.

## What each test needs

| Test | Measures | Best source | Without it |
|---|---|---|---|
| Drive (24 in) | distance | vertical tracking wheel | drive motor encoders |
| Turn (90 degrees) | heading | IMU | tracking wheels or drive motor encoders |

No particular sensor is required. LemLib uses the drive motors for whatever is missing.
When a test lacks the best source, the message line says **Approx.** Motor encoders count
wheel slip as movement, so treat those numbers as a rough guide.

A sensor you **have configured** must be working. Otherwise the test is refused, the
controller shows `SENSOR!` and the Brain names the problem.

## Run a test

1. Clear space in front of the robot and tap **Start tuner**.
2. Press **X** to choose Drive or Turn.
3. Press **A** to run. **B** or a joystick stops it.
4. Adjust and repeat. After each completed test the next goes the opposite way.

| Controller | Action |
|---|---|
| Up / Down | choose kP, kI or kD |
| Left / Right | decrease / increase (hold to repeat) |
| L1 / R1 | smaller / larger step (0.001 to 10) |
| Y | restore the values written in the code |

## Read the result

The graph shows the response, the target and the previous run. **Overshoot** is how far it
went past, **settle time** is when it stayed within 1 in or 2 degrees, and **final error**
is what remained.

**Values are not saved.** They last until the program restarts. Copy good ones into
`lateralPID` or `angularPID` in `src/main.cpp`.
