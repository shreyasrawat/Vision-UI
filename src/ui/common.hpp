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

// Palette, after the dark theme of skyloft.tech: deep navy, soft blue-white
// text, hairline edges and one blue accent. Green, amber and red only ever
// report status.
namespace color {
constexpr std::uint32_t background = 0x0B1630;
constexpr std::uint32_t surface = 0x101E3D;
constexpr std::uint32_t raised = 0x1A2B52;   // pressed, and the robot body
constexpr std::uint32_t selected = 0x233966; // fill of the active choice
constexpr std::uint32_t border = 0x27365A;   // control edges, gridlines, tracks
constexpr std::uint32_t text = 0xDCE5F8;
constexpr std::uint32_t muted = 0x8C9CBF;
constexpr std::uint32_t accent = 0x6C9BE8;   // forward, measured, progress
constexpr std::uint32_t steel = 0x66779F;    // previous run
constexpr std::uint32_t reverse = 0xC3CEE6;  // reverse moves, target line
constexpr std::uint32_t violet = 0x9E9BD4;   // turns
constexpr std::uint32_t green = 0x63B596;    // healthy
constexpr std::uint32_t amber = 0xD8B06A;    // warning
constexpr std::uint32_t red = 0xD97B81;      // fault
}

// Corner radius of cards. Buttons are fully rounded.
constexpr int cardRadius = 10;
// Colour changes on press and release.
constexpr int transitionMs = 120;

// Montserrat is the only family in the PROS build; these are its roles.
namespace type {
inline const lv_font_t* caption() { return &lv_font_montserrat_10; } // labels, units
inline const lv_font_t* body() { return &lv_font_montserrat_12; }    // details, controls
inline const lv_font_t* value() { return &lv_font_montserrat_14; }   // primary buttons
inline const lv_font_t* number() { return &lv_font_montserrat_16; }  // titles, gains
inline const lv_font_t* large() { return &lv_font_montserrat_18; }   // current step
inline const lv_font_t* reading() { return &lv_font_montserrat_24; } // card readings
}

// The one thing about the whole system most worth knowing right now, taken from
// the latest status: what is still loading, missing or low, else the charge.
struct Condition {
	char text[20];
	std::uint32_t color;
};
Condition systemCondition(const SystemStatus& status);
// Gives a touch target the shared pressed colour and fade.
void makePressable(lv_obj_t* object);

inline lv_color_t hex(std::uint32_t value) {
	return lv_color_hex(value);
}

// A rounded rectangle with no padding or scrolling.
lv_obj_t* makeBox(lv_obj_t* parent, int x, int y, int width, int height,
				  std::uint32_t fill = color::surface, int radius = cardRadius);
lv_obj_t* makeLabel(lv_obj_t* parent, int x, int y, const lv_font_t* font,
					std::uint32_t textColor, const char* text);
lv_obj_t* makeButton(lv_obj_t* parent, int x, int y, int width, int height,
					 const char* text, const lv_font_t* font,
					 lv_event_cb_t onClick, void* userData);
// Only redraws when the text actually changes.
void setText(lv_obj_t* label, const char* text);
void setTextColor(lv_obj_t* label, std::uint32_t value);
void setHighlighted(lv_obj_t* button, bool highlighted, std::uint32_t tint = color::accent);

void createAutonPage(lv_obj_t* page, Backend& backend);
void updateAutonPage(std::uint32_t elapsedMs);
void updateAutonStatus(const SystemStatus& status);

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
