# Extending the code

Read [Architecture](ARCHITECTURE.md) first. Any `.cpp` file you add under `src/` is built
automatically.

## A button that toggles a piston

Mechanisms in the list act while a button is held. For a toggle, declare the piston in
`src/main.cpp` and leave it out of the list:

```cpp
pros::adi::Pneumatics wing('B', false);
```

Add it to `include/devices.hpp`:

```cpp
extern pros::adi::Pneumatics wing;
```

Then in the `opcontrol` loop in `src/controls.cpp`:

```cpp
if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_Y)) {
    wing.toggle();
}
```

The PID tuner also uses Y while it is on.

To use the same piston in autonomous as well, list it without buttons:
`robot::pistonMechanism("wing", wing)`.

## Arcade, tank or other driving

`src/controls.cpp` calls `chassis.arcade(leftY, rightX)`. For tank control, read the right
stick's Y axis and call:

```cpp
chassis.tank(controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y),
             controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_Y));
```

## A new kind of autonomous step

See [Autonomous routines](AUTONOMOUS.md#adding-another-kind-of-step).

## Show a new reading on the Brain

For example, a distance sensor:

1. Add a field to `ui::SystemStatus` in `include/ui/model.hpp`, such as
   `float distanceMm = 0;`.
2. Fill it in `RobotBackend::readStatus` in `src/robot.cpp`. Pass the sensor in through
   `robot::Hardware` (`include/robot.hpp`), as a pointer so it can be absent.
3. Show it in `src/ui/page_diag.cpp` with `showNumber` on a free card.

Screen code never reads devices directly; it only reads `SystemStatus`.

## A new page

Follow [UI customization](UI_CUSTOMIZATION.md#adding-a-page). The rail is full, so also
lower `entryHeight` in `src/ui/ui.cpp` (48 fits four pages and the Theme button).

## Rules that prevent crashes

- Change widgets only from LVGL timers and event callbacks.
- Guard data shared between tasks with a mutex.
- Don't hold a mutex in driver control during field control; the field can delete that
  task while it holds the lock.

## Send it back

Open an issue or pull request on
[GitHub](https://github.com/shreyasrawat/Vision-UI). See
[CONTRIBUTING.md](https://github.com/shreyasrawat/Vision-UI/blob/main/CONTRIBUTING.md).
