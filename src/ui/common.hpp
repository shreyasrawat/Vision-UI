#pragma once

// Shared look and widgets for the Brain screen pages.

#include "liblvgl/lvgl.h"
#include "ui/model.hpp"

#include <cstdint>

namespace ui {

// Screen layout: a swipeable column of pages with a navigation rail on the right.
constexpr int screenWidth = 480;
constexpr int screenHeight = 240;
constexpr int railWidth = 44;
constexpr int pageWidth = screenWidth - railWidth;

// Palette: black base, navy surfaces, a few accents with fixed meanings.
namespace color {
constexpr std::uint32_t background = 0x04060C;
constexpr std::uint32_t surface = 0x0C1430;
constexpr std::uint32_t raised = 0x152250;
constexpr std::uint32_t border = 0x26376E;
constexpr std::uint32_t text = 0xEEF3FF;
constexpr std::uint32_t muted = 0x8796C0;
constexpr std::uint32_t cyan = 0x38D6F5;   // selection, forward, measured
constexpr std::uint32_t amber = 0xFFB547;  // reverse, target, warning
constexpr std::uint32_t violet = 0x9C8CFF; // turns, previous run
constexpr std::uint32_t green = 0x3BE08F;  // healthy
constexpr std::uint32_t red = 0xFF5A6E;    // fault
}

inline lv_color_t hex(std::uint32_t value) {
	return lv_color_hex(value);
}

// A rounded rectangle with no padding or scrolling.
lv_obj_t* makeBox(lv_obj_t* parent, int x, int y, int width, int height,
				  std::uint32_t fill = color::surface, int radius = 6);
lv_obj_t* makeLabel(lv_obj_t* parent, int x, int y, const lv_font_t* font,
					std::uint32_t textColor, const char* text);
lv_obj_t* makeButton(lv_obj_t* parent, int x, int y, int width, int height,
					 const char* text, const lv_font_t* font,
					 lv_event_cb_t onClick, void* userData);
// Only redraws when the text actually changes.
void setText(lv_obj_t* label, const char* text);
void setTextColor(lv_obj_t* label, std::uint32_t value);
void setHighlighted(lv_obj_t* button, bool highlighted, std::uint32_t accent = color::cyan);

void createAutonPage(lv_obj_t* page, Backend& backend);
void updateAutonPage(std::uint32_t elapsedMs);

void createDiagnosticsPage(lv_obj_t* page);
void updateDiagnosticsPage(const SystemStatus& status);
// Worst condition on any diagnostics tab, used for the alert dot on the
// navigation rail.
std::uint32_t diagnosticsAlertColor(const SystemStatus& status);

void createPidPage(lv_obj_t* page, Backend& backend);
void updatePidPage(const PidView& view);

// Builds the separate screen shown during a match and returns it.
lv_obj_t* createMatchScreen();
}
