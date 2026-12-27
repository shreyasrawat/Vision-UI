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

## Find good values

Tune **Turn** first, then **Drive**. Use a charged battery on field tiles with at least 3 feet
clear in front and behind. Keep hands clear: L1 and R1 also move any mechanism bound to them.

| Gain | Job | Too low | Too high |
|---|---|---|---|
| kP | pushes toward the target | slow or stops short | overshoots and wobbles |
| kD | brakes | overshoots | jerky or slow |
| kI | fixes a small leftover error | leave at 0 unless needed | |

1. Set kI and kD to 0.
2. Raise kP until the robot overshoots and wobbles back.
3. Raise kD until the wobble stops.
4. Alternate between kP and kD, undoing any change that makes it worse.

Aim for overshoot under 5%, the shortest settle time you can get, and a final error under
0.5 in or 1 degree.

## Read the result

The graph shows the response, the target and the previous run. **Overshoot** is how far it
went past, **settle time** is when it stayed within 1 in or 2 degrees, and **final error**
is what remained.

**Values are not saved.** They last until the program restarts. Copy good ones into
`lateralPID` or `angularPID` in `src/main.cpp`.

## Other controller settings

These are set in code only.

| Setting | Meaning |
|---|---|
| anti windup | limits kI buildup; matters only if kI is used |
| small error range and timeout | the move ends after staying this close for this long |
| large error range and timeout | same with a wider range, in case it cannot get closer |
| slew | maximum acceleration; lower is gentler, 0 turns it off |
