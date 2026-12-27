# Brain screen and PID tuner

Swipe up or down on the Brain, or tap the rail on the right. **Theme**, at the bottom of the
rail, switches between Dark and Light.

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
- The preview shows the planned targets in one colour; a ring circles the robot while it turns.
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
| Lift | the same for motor mechanisms |
| Your mechanism | the same, for a mechanism with [its own tab](CONFIGURATION.md#a-stats-tab-of-its-own) |
| Odom | X, Y, heading, and each configured tracking wheel sensor |
| IMU | status, heading, total rotation, pitch, roll |
| Battery | robot charge, temperature, voltage; controller link and charge |

- Only configured devices are shown. A tab marked `1/2` has another page: tap it again.
- Temperatures: green below 45 °C, amber from 45 °C, red from 55 °C (motors start
  limiting themselves). Unplugged devices are red.
- A dot on a tab shows which one needs attention. The dot on the rail repeats it
  on every page.

## PID: graphs and tuning
Tap **Start tuner** on the Brain, then press **A** on the controller. Controls, sensor
needs and results are in [PID_TUNING.md](PID_TUNING.md).

## More
- Configuring mechanisms and sensors: [CONFIGURATION.md](CONFIGURATION.md)
- Writing routines: [AUTONOMOUS.md](AUTONOMOUS.md)
- Code layout: [ARCHITECTURE.md](ARCHITECTURE.md)
