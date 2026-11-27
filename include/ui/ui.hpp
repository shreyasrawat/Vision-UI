#pragma once

#include "ui/model.hpp"

namespace ui {
// Reads the field picture (square 24-bit BMP, 224 to 1024 pixels wide). If it
// cannot be read a drawn field is used. Does not touch LVGL. Call before create.
void prepareFieldImage(const char* path);
// Builds the three-page Brain interface on the active LVGL screen. Call once.
// After this returns, the screen updates itself.
void create(Backend& backend);
}
