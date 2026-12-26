#pragma once

#include "ui/model.hpp"

namespace ui {
// Reads the field picture (square 24-bit BMP, 224 to 1024 pixels wide). If it
// cannot be read a drawn field is used. Does not touch LVGL. Call before create.
void prepareFieldImage(const char* path);
// Reads the picture shown during a match (PNG, up to 1024 x 600; it is scaled to
// fit the screen). If it cannot be read a text page is shown instead. Does not
// touch LVGL. Call before create.
void prepareMatchImage(const char* path);
// Reads the theme chosen last time from a text file; the Theme button writes it.
// Dark when there is no file. Does not touch LVGL. Call before create.
void prepareTheme(const char* path);
// Builds the three-page Brain interface on the active LVGL screen. Call once.
// After this returns, the screen updates itself.
void create(Backend& backend);
}
