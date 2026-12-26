#pragma once

// Every colour on the Brain screen. To restyle the interface, edit the two
// palettes below; nothing else defines colours.

#include <cstdint>

namespace ui {

struct Palette {
	std::uint32_t background; // pages and navigation rail
	std::uint32_t surface;    // cards, panels and unselected buttons
	std::uint32_t raised;     // secondary surface: pressed, gridlines, robot body
	std::uint32_t selected;   // fill of the active choice
	std::uint32_t onSelected; // text and icons on that fill
	std::uint32_t border;     // dividers, control edges, tracks
	std::uint32_t text;
	std::uint32_t muted;      // secondary text
	std::uint32_t accent;     // header stripe; paths, measured, progress
	std::uint32_t steel;      // previous run
	std::uint32_t reverse;    // target line
	std::uint32_t green;      // healthy
	std::uint32_t amber;      // warning
	std::uint32_t red;        // fault
};

constexpr Palette darkPalette{
	.background = 0x0E1218, .surface = 0x181E25, .raised = 0x1C2028,
	.selected = 0xEEF0F4,   .onSelected = 0x0E1218, .border = 0x252B34,
	.text = 0xEEF0F4,       .muted = 0xA0A7B2,  .accent = 0x0099CC,
	.steel = 0x6B7482,      .reverse = 0xC3CEE6,
	.green = 0x55C99A,      .amber = 0xD8B06A,  .red = 0xE87991,
};

// The same hues, darkened where needed to stay readable on white.
constexpr Palette lightPalette{
	.background = 0xF2F4F7, .surface = 0xFFFFFF, .raised = 0xE3E7ED,
	.selected = 0x181E25,   .onSelected = 0xFFFFFF, .border = 0xD0D6DF,
	.text = 0x12161C,       .muted = 0x56606E,  .accent = 0x0099CC,
	.steel = 0x8A94A3,      .reverse = 0x5F6E8C,
	.green = 0x1C7F59,      .amber = 0x8F6200,  .red = 0xBD3357,
};

// The palette in use.
inline Palette color = darkPalette;

inline bool lightTheme() {
	return color.background == lightPalette.background;
}
}
