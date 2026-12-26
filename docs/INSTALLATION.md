# Installation

## You need

- A VEX V5 Brain and controller
- The [PROS extension for VS Code](https://pros.cs.purdue.edu/v5/getting-started/index.html),
  which installs the compiler and the `pros` command
- A USB cable, or the controller radio link
- Optional: a microSD card for the field and match pictures

LemLib and LVGL are already included in the repository.

## Steps

1. Clone the repository:
   ```
   git clone https://github.com/shreyasrawat/Vision-UI.git
   ```
2. Open the folder in VS Code.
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

| File | Used for | Accepted format | Without it |
|---|---|---|---|
| `sdcard/override.bmp` | field picture on AUTO | square, 24-bit uncompressed BMP, 224 to 1024 px | a drawn tiled field |
| `sdcard/brainscreen.png` | match screen | PNG up to 1024 x 600 and 2 MB | a "MATCH MODE" text page |

The Brain also writes `theme.txt` to the card to remember the chosen theme.

Both pictures are read once at startup. Restart the program after changing the card.
