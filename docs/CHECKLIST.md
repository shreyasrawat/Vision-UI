# First checks and match day

## Check it works

Do this before driving, and again after any wiring change.

### Wheels off the ground

1. Prop the robot up so no wheel touches anything.
2. Open **STATS**. A dot on a tab means something needs attention.
3. Open **Drive** and **Lift**. "Unplugged" means a loose cable or a wrong port.
4. Push the left stick forward gently. Every wheel should drive forward. If one does not,
   add or remove the minus sign on its port and upload again. Motors fighting each other
   overheat and can break gears.
5. Push the right stick right. Left wheels go forward, right wheels backward.

### On the ground

1. Restart the program, open **STATS > Odom** and push the robot straight forward exactly 24
   inches by hand. Y should rise by about 24, and the vertical wheel reading should go up.
2. If the reading goes down, reverse the sensor with a minus sign on its port:
   `pros::Rotation vertical(-N);`
3. If the distance is wrong, check the tracking wheel size.
4. Turn the robot right by hand. Heading should rise, about 90 per quarter turn.
5. Tap through every other screen once.

## Match day

Before leaving the pits:

- Robot and controller batteries at 60% or more
- No amber or red dots on **STATS**, and motors cooled down
- The **A** practice button removed from `src/controls.cpp` (it also works in a match)

At the field:

1. Place the robot on its start spot, facing the start heading.
2. Start the program and do not touch the robot until calibration finishes.
3. Tap **AUTO** and tap your routine. The choice goes back to the first routine whenever the
   program restarts, so check it every match.
4. Confirm the top right says **Ready**.

During autonomous the screen shows **Locked** and the routine cannot be changed. During
driver control with field control it shows the match picture and ignores touches.
