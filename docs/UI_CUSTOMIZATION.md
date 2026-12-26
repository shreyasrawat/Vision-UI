# UI customization

The screen is 480 x 240: a 436 px page area and a 44 px navigation rail.

## Without changing code

- **Field picture:** replace `override.bmp` on the SD card (square, 24-bit uncompressed
  BMP, 224 to 1024 px). It is blended toward the background so paths stay visible.
- **Match picture:** replace `brainscreen.png` (PNG up to 1024 x 600, 2 MB). It is scaled
  to fit, on black, with the outer 1 px of the source trimmed.

## Themes

The **Theme** button at the bottom of the rail switches between Dark (the default) and
Light. The choice is saved as `theme.txt` on the SD card; without a card it starts Dark.

All colours are in `src/ui/theme.hpp`. Use `color.<name>` in screen code. The field picture
and the path drawn on it always use `darkPalette`, and the match screen stays black.

Switching deletes and recreates the widgets, so a page's create function must be safe to
run again.

## In code

| To change | Edit |
|---|---|
| colours | `darkPalette` and `lightPalette` in `src/ui/theme.hpp` |
| fonts | `namespace type` in `src/ui/common.hpp` |
| corner radius, press fade time | `cardRadius`, `transitionMs` in `src/ui/common.hpp` |
| navigation icons and names | `navEntries` in `src/ui/ui.cpp` |
| AUTO page | `src/ui/page_auton.cpp` |
| STATS page, temperature and charge thresholds | `src/ui/page_diag.cpp` |
| PID page | `src/ui/page_pid.cpp` |
| match screen | `src/ui/page_match.cpp` |

Green, amber and red are used only to report status.

## Adding a page

1. Add `src/ui/page_yours.cpp` with a create function and, if needed, an update function.
2. Declare them in `src/ui/common.hpp`.
3. In `src/ui/ui.cpp`, raise `pageCount`, add a `navEntries` item, call the create function
   in `create()`, and call the update function from a timer.

## Rules

- Change widgets only inside LVGL timers or event callbacks. `lv_lock` does nothing in this
  PROS build.
- UI code reads the robot only through `ui::Backend` (`include/ui/model.hpp`). Add a method
  there and implement it in `src/robot.cpp`.
- The STATS page shows only what `ui::SystemStatus` says exists.
- Use `setText` and `setTextColor` so the screen redraws only when something changes.
