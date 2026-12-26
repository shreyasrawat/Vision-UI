#include "ui/ui.hpp"
#include "common.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace ui {

lv_obj_t* makeBox(lv_obj_t* parent, int x, int y, int width, int height,
				  std::uint32_t fill, int radius) {
	lv_obj_t* box = lv_obj_create(parent);
	lv_obj_remove_style_all(box);
	lv_obj_set_pos(box, x, y);
	lv_obj_set_size(box, width, height);
	lv_obj_set_style_bg_color(box, hex(fill), 0);
	lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(box, radius, 0);
	lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
	if (radius == cardRadius) {
		// A hairline edge. An outline, unlike a border, does not move the contents.
		lv_obj_set_style_outline_width(box, 1, 0);
		lv_obj_set_style_outline_pad(box, -1, 0);
		lv_obj_set_style_outline_color(box, hex(color.border), 0);
		lv_obj_set_style_outline_opa(box, LV_OPA_60, 0);
	}
	return box;
}

lv_obj_t* makeLabel(lv_obj_t* parent, int x, int y, const lv_font_t* font,
					std::uint32_t textColor, const char* text) {
	lv_obj_t* label = lv_label_create(parent);
	lv_obj_set_pos(label, x, y);
	lv_obj_set_style_text_font(label, font, 0);
	lv_obj_set_style_text_color(label, hex(textColor), 0);
	lv_label_set_text(label, text);
	return label;
}

lv_obj_t* makeButton(lv_obj_t* parent, int x, int y, int width, int height,
					 const char* text, const lv_font_t* font,
					 lv_event_cb_t onClick, void* userData) {
	lv_obj_t* button = makeBox(parent, x, y, width, height, color.surface);
	lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_outline_width(button, 0, 0);
	lv_obj_set_style_border_width(button, 1, 0);
	lv_obj_set_style_border_color(button, hex(color.border), 0);
	makePressable(button);
	lv_obj_t* label = makeLabel(button, 0, 0, font, color.text, text);
	lv_obj_center(label);
	if (onClick != nullptr) {
		lv_obj_add_event_cb(button, onClick, LV_EVENT_CLICKED, userData);
	}
	return button;
}

void makePressable(lv_obj_t* object) {
	// Only colours animate: they cost one small redraw, unlike opacity or size.
	static const lv_style_prop_t properties[] = {LV_STYLE_BG_COLOR, LV_STYLE_BORDER_COLOR,
												 LV_STYLE_PROP_INV};
	static lv_style_transition_dsc_t fade;
	static lv_style_t released;
	static bool ready = false;
	if (!ready) {
		ready = true;
		lv_style_transition_dsc_init(&fade, properties, lv_anim_path_ease_out, transitionMs, 0,
									 nullptr);
		lv_style_init(&released);
		lv_style_set_transition(&released, &fade);
	}
	lv_obj_add_flag(object, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_style(object, &released, LV_STATE_DEFAULT);
	lv_obj_set_style_bg_color(object, hex(color.raised), LV_STATE_PRESSED);
}

Condition systemCondition(const SystemStatus& status) {
	Condition result{"", color.amber};
	if (status.hasImu && !status.imu.connected) {
		std::snprintf(result.text, sizeof(result.text), "No IMU");
		result.color = color.red;
	} else if (status.imuCalibrating) {
		std::snprintf(result.text, sizeof(result.text), "Calibrating");
	} else if (!status.controllerConnected) {
		std::snprintf(result.text, sizeof(result.text), "No remote");
		result.color = color.red;
	} else if (status.batteryPercent < lowBatteryPercent) {
		std::snprintf(result.text, sizeof(result.text), "Low %.0f%%",
					  static_cast<double>(status.batteryPercent));
		result.color = color.red;
	} else {
		std::snprintf(result.text, sizeof(result.text), LV_SYMBOL_BATTERY_FULL " %.0f%%",
					  static_cast<double>(status.batteryPercent));
		result.color = color.muted;
	}
	return result;
}

void setText(lv_obj_t* label, const char* text) {
	if (std::strcmp(lv_label_get_text(label), text) != 0) {
		lv_label_set_text(label, text);
	}
}

void setTextColor(lv_obj_t* label, std::uint32_t value) {
	const lv_color_t current = lv_obj_get_style_text_color(label, LV_PART_MAIN);
	if (!lv_color_eq(current, hex(value))) {
		lv_obj_set_style_text_color(label, hex(value), 0);
	}
}

// The active choice is filled, with only a faintly tinted edge.
void setHighlighted(lv_obj_t* button, bool highlighted, std::uint32_t tint) {
	const lv_color_t edge = highlighted
		? lv_color_mix(hex(tint), hex(color.selected), LV_OPA_40)
		: hex(color.border);
	lv_obj_set_style_bg_color(button, hex(highlighted ? color.selected : color.surface), 0);
	lv_obj_set_style_border_color(button, edge, 0);
	lv_obj_set_style_border_width(button, highlighted ? 2 : 1, 0);
	lv_obj_set_style_outline_width(button, 0, 0);
}

namespace {
constexpr int pageCount = 3;
// The pages share the rail with a shorter Theme button underneath.
constexpr int entryHeight = 64;
constexpr int headerHeight = 3;
constexpr int themeHeight = screenHeight - headerHeight - pageCount * entryHeight;
constexpr std::uint32_t framePeriodMs = 40;
constexpr std::uint32_t statusPeriodMs = 250;
constexpr std::uint32_t pidPeriodMs = 100;
constexpr std::uint32_t modePeriodMs = 100;

struct NavEntry {
	const char* icon;
	const char* caption;
};
constexpr NavEntry navEntries[pageCount] = {
	{LV_SYMBOL_PLAY, "Auto"},
	{LV_SYMBOL_CHARGE, "Stats"},
	{LV_SYMBOL_SETTINGS, "PID"},
};

Backend* backend = nullptr;
lv_obj_t* tileView = nullptr;
lv_obj_t* pages[pageCount];
lv_obj_t* navButtons[pageCount];
lv_obj_t* navMarkers[pageCount];
lv_obj_t* navIcons[pageCount];
lv_obj_t* navCaptions[pageCount];
lv_obj_t* alertDot = nullptr;
// System condition on the STATS and PID pages; AUTO shows it in its own header.
lv_obj_t* conditionLabels[2];
int activePage = -1;
std::string themePath;

SystemStatus status;
PidView pidView;

// Everything that animates or reads the robot; all paused during a match.
lv_timer_t* pageTimers[3];
lv_obj_t* mainScreen = nullptr;
lv_obj_t* matchScreen = nullptr;
bool matchShown = false;

void showActivePage(int index) {
	if (index == activePage) {
		return;
	}
	activePage = index;
	for (int i = 0; i < pageCount; ++i) {
		const bool active = i == index;
		setTextColor(navIcons[i], active ? color.onSelected : color.muted);
		setTextColor(navCaptions[i], active ? color.onSelected : color.muted);
		if (active) {
			lv_obj_remove_flag(navMarkers[i], LV_OBJ_FLAG_HIDDEN);
		} else {
			lv_obj_add_flag(navMarkers[i], LV_OBJ_FLAG_HIDDEN);
		}
	}
}

void onNavClicked(lv_event_t* event) {
	const int index = static_cast<int>(
		reinterpret_cast<std::intptr_t>(lv_event_get_user_data(event)));
	lv_tileview_set_tile_by_index(tileView, 0, index, LV_ANIM_ON);
	showActivePage(index);
}

void onPageChanged(lv_event_t*) {
	lv_obj_t* tile = lv_tileview_get_tile_active(tileView);
	for (int i = 0; i < pageCount; ++i) {
		if (pages[i] == tile) {
			showActivePage(i);
		}
	}
}

// The timers run inside LVGL's own task, which is the only safe place to touch
// widgets on PROS (lv_lock does nothing in this build).
void onFrame(lv_timer_t*) {
	if (activePage == 0) {
		updateAutonPage(framePeriodMs);
	}
}

void onStatus(lv_timer_t*) {
	backend->readStatus(status);
	const std::uint32_t alert = diagnosticsAlertColor(status);
	if (alert == color.green) {
		lv_obj_add_flag(alertDot, LV_OBJ_FLAG_HIDDEN);
	} else {
		lv_obj_remove_flag(alertDot, LV_OBJ_FLAG_HIDDEN);
		lv_obj_set_style_bg_color(alertDot, hex(alert), 0);
	}
	const Condition condition = systemCondition(status);
	for (lv_obj_t* label : conditionLabels) {
		setText(label, condition.text);
		setTextColor(label, condition.color);
	}
	updateAutonStatus(status);
	updateDiagnosticsPage(status);
}

void onPid(lv_timer_t*) {
	backend->readPid(pidView);
	updatePidPage(pidView);
}

// Swaps between the full interface and the static match screen. LVGL only draws
// the loaded screen, so nothing on the interface is rendered during a match.
void onMode(lv_timer_t*) {
	const bool match = backend->driverMatchRunning();
	if (match == matchShown) {
		return;
	}
	matchShown = match;
	for (lv_timer_t* timer : pageTimers) {
		if (match) {
			lv_timer_pause(timer);
		} else {
			lv_timer_resume(timer);
		}
	}
	// Drop any touch or swipe that was in progress on the old screen.
	lv_indev_reset(nullptr, nullptr);
	lv_screen_load(match ? matchScreen : mainScreen);
}

void rebuild(void*);

void saveTheme() {
	std::FILE* file = themePath.empty() ? nullptr : std::fopen(themePath.c_str(), "w");
	if (file != nullptr) {
		std::fputs(lightTheme() ? "light\n" : "dark\n", file);
		std::fclose(file);
	}
}

void onThemeClicked(lv_event_t*) {
	color = lightTheme() ? darkPalette : lightPalette;
	saveTheme();
	// Not from inside this event: the button that sent it is about to be deleted.
	lv_async_call(rebuild, nullptr);
}

// A half-filled circle. The filled half changes side with the theme.
void drawThemeIcon(lv_event_t* event) {
	lv_area_t bounds;
	lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(event)), &bounds);
	lv_draw_arc_dsc_t arc;
	lv_draw_arc_dsc_init(&arc);
	arc.center.x = bounds.x1 + 8;
	arc.center.y = bounds.y1 + 8;
	arc.radius = 8;
	arc.color = hex(color.muted);
	arc.width = 2;
	arc.start_angle = 0;
	arc.end_angle = 360;
	lv_draw_arc(lv_event_get_layer(event), &arc);
	arc.width = 8; // as wide as the radius: a solid half disc
	arc.start_angle = lightTheme() ? 270 : 90;
	arc.end_angle = lightTheme() ? 90 : 270;
	lv_draw_arc(lv_event_get_layer(event), &arc);
}

void createNavigationRail(lv_obj_t* screen) {
	lv_obj_t* rail = makeBox(screen, pageWidth, headerHeight, railWidth, screenHeight - headerHeight,
							 color.background, 0);
	makeBox(rail, 0, 0, 1, screenHeight - headerHeight, color.border, 0);
	for (int i = 0; i < pageCount; ++i) {
		lv_obj_t* button = makeBox(rail, 0, i * entryHeight, railWidth, entryHeight,
								   color.background, 0);
		makePressable(button);
		lv_obj_add_event_cb(button, onNavClicked, LV_EVENT_CLICKED,
							reinterpret_cast<void*>(static_cast<std::intptr_t>(i)));
		navButtons[i] = button;
		// A soft pill behind the active entry, created first so it sits underneath.
		navMarkers[i] = makeBox(button, 4, 7, railWidth - 8, entryHeight - 14, color.selected, 14);
		lv_obj_add_flag(navMarkers[i], LV_OBJ_FLAG_HIDDEN);

		navIcons[i] = makeLabel(button, 0, 0, &lv_font_montserrat_20, color.muted, navEntries[i].icon);
		lv_obj_align(navIcons[i], LV_ALIGN_CENTER, 0, -9);
		navCaptions[i] = makeLabel(button, 0, 0, type::caption(), color.muted, navEntries[i].caption);
		lv_obj_align(navCaptions[i], LV_ALIGN_CENTER, 0, 14);
	}
	alertDot = makeBox(navButtons[1], railWidth - 11, 9, 7, 7, color.red, LV_RADIUS_CIRCLE);
	lv_obj_add_flag(alertDot, LV_OBJ_FLAG_HIDDEN);

	lv_obj_t* theme = makeBox(rail, 0, pageCount * entryHeight, railWidth, themeHeight,
							  color.background, 0);
	makePressable(theme);
	lv_obj_add_event_cb(theme, onThemeClicked, LV_EVENT_CLICKED, nullptr);
	lv_obj_t* icon = makeBox(theme, (railWidth - 17) / 2, 8, 17, 17, color.background, 0);
	lv_obj_set_style_bg_opa(icon, LV_OPA_TRANSP, 0);
	lv_obj_add_event_cb(icon, drawThemeIcon, LV_EVENT_DRAW_MAIN, nullptr);
	lv_obj_t* caption = makeLabel(theme, 0, 0, type::caption(), color.muted, "Theme");
	lv_obj_align(caption, LV_ALIGN_BOTTOM_MID, 0, -6);
}

// Creates every widget of the interface in the current palette.
void build(int page) {
	lv_obj_t* screen = mainScreen;
	lv_obj_set_style_bg_color(screen, hex(color.background), 0);
	lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
	lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

	tileView = lv_tileview_create(screen);
	lv_obj_set_pos(tileView, 0, 0);
	lv_obj_set_size(tileView, pageWidth, screenHeight);
	lv_obj_set_style_bg_color(tileView, hex(color.background), 0);
	lv_obj_set_scrollbar_mode(tileView, LV_SCROLLBAR_MODE_OFF);
	lv_obj_add_event_cb(tileView, onPageChanged, LV_EVENT_VALUE_CHANGED, nullptr);

	for (int i = 0; i < pageCount; ++i) {
		int directions = LV_DIR_NONE;
		if (i > 0) {
			directions |= LV_DIR_TOP;
		}
		if (i + 1 < pageCount) {
			directions |= LV_DIR_BOTTOM;
		}
		pages[i] = lv_tileview_add_tile(tileView, 0, i, static_cast<lv_dir_t>(directions));
		lv_obj_remove_flag(pages[i], LV_OBJ_FLAG_SCROLLABLE);
	}
	// Above the pages, so it stays put while they scroll.
	makeBox(screen, 0, 0, screenWidth, headerHeight, color.accent, 0);

	createNavigationRail(screen);
	createAutonPage(pages[0], *backend);
	createDiagnosticsPage(pages[1]);
	createPidPage(pages[2], *backend);
	// Right-aligned in space each page already leaves empty.
	conditionLabels[0] = makeLabel(pages[1], 0, 0, type::caption(), color.muted, "");
	lv_obj_align(conditionLabels[0], LV_ALIGN_TOP_RIGHT, -8, 43);
	conditionLabels[1] = makeLabel(pages[2], 0, 0, type::caption(), color.muted, "");
	lv_obj_align(conditionLabels[1], LV_ALIGN_TOP_RIGHT, -(pageWidth - 292), 13);

	lv_obj_update_layout(screen);
	lv_tileview_set_tile_by_index(tileView, 0, page, LV_ANIM_OFF);
	activePage = -1;
	showActivePage(page);
}

// Widgets take their colours when they are made, so a theme change makes them
// again. Deleting the old ones first frees everything they used.
void rebuild(void*) {
	const int page = activePage;
	lv_obj_clean(mainScreen);
	build(page);
	onStatus(nullptr);
	onPid(nullptr);
}
}

void prepareTheme(const char* path) {
	themePath = path;
	color = darkPalette;
	std::FILE* file = std::fopen(path, "r");
	if (file != nullptr) {
		char word[8] = {};
		if (std::fscanf(file, "%5s", word) == 1 && std::strcmp(word, "light") == 0) {
			color = lightPalette;
		}
		std::fclose(file);
	}
}

void create(Backend& source) {
	backend = &source;
	mainScreen = lv_screen_active();
	build(0);

	matchScreen = createMatchScreen();
	pageTimers[0] = lv_timer_create(onFrame, framePeriodMs, nullptr);
	pageTimers[1] = lv_timer_create(onStatus, statusPeriodMs, nullptr);
	pageTimers[2] = lv_timer_create(onPid, pidPeriodMs, nullptr);
	lv_timer_create(onMode, modePeriodMs, nullptr);
	onStatus(nullptr); // fill the pages before they are first drawn
	onPid(nullptr);
	onMode(nullptr); // the program may start with a match already running
}
}
