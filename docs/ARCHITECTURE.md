# Architecture

```
src/main.cpp ── devices, initialize()
     │                 │
     │          src/controls.cpp ── opcontrol(), autonomous()
     ▼
src/robot.cpp ── RobotBackend (implements ui::Backend)
     ├── src/pid_tuner.cpp   tuner logic, no PROS calls
     ├── src/autons.cpp      routines and runner
     └── src/ui/             LVGL pages
```

## Files

| File | Contents |
|---|---|
| `src/main.cpp` | ports, measurements, PID values, device objects, `initialize()` |
| `src/controls.cpp` | driver control, autonomous entry, `disabled()` |
| `include/devices.hpp` | devices and mechanisms shared with `controls.cpp` |
| `include/robot.hpp` | `Mechanism` and `Hardware`, the configuration types |
| `src/robot.cpp` | connects hardware to the screen and tuner |
| `src/autons.cpp` | routines and the code that runs them |
| `src/pid_tuner.cpp` | controller input, test recording, metrics |
| `include/ui/model.hpp` | plain data and the `Backend` interface |
| `src/ui/ui.cpp` | navigation, timers, shared widgets |
| `src/ui/page_*.cpp` | one file per screen |
| `src/ui/path_preview.hpp` | turns a routine into an animation timeline |
| `src/ui/trend.hpp` | short history of a reading |

The device objects stay in one file (`main.cpp`) so C++ constructs them in the order written.

## Configuration flow

`main.cpp` builds a `robot::Hardware`. Optional sensors are `nullptr` when absent, and
mechanisms are a list. `robot.cpp` turns that into a `ui::SystemStatus` with counts and
"has it" flags, so the screen only shows what exists. `controls.cpp` walks the same
mechanism list.

## Boundaries

- `src/ui/` never touches motors or sensors. It asks a `ui::Backend`.
- `pid_tuner` receives an `Input` and returns a `Command`. `robot.cpp` carries it out.

## Tasks and timing

| Where | Period | Work |
|---|---|---|
| `opcontrol` loop | 10 ms | driver input, tuner |
| LVGL timer: preview | 40 ms | route animation |
| LVGL timer: status | 250 ms | diagnostics |
| LVGL timer: PID | 100 ms | graph and gains |
| LVGL timer: mode | 100 ms | match screen swap |

- LVGL has no working lock on PROS, so `startInterface` raises its task priority while it
  builds widgets.
- `tunerMutex` guards the tuner, which both the control loop and the screen use. During
  field control with the tuner off, driver control does not take it, because the field can
  delete a task while it holds a mutex.
- During a match the other timers are paused and only the static screen is drawn.

## Memory

Screen buffers are fixed-size arrays. The match PNG is loaded into a `std::vector` at
startup and freed after decoding.

## PID tuner and LemLib

LemLib stores gains as `const` members, so `robot.cpp` destroys and rebuilds the PID object
in place when gains change, only while no motion is running. Check this when upgrading
LemLib.
