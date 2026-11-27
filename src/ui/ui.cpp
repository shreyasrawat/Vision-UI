#include "ui/ui.hpp"
#include "common.hpp"

#include <cstring>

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
	lv_obj_t* button = makeBox(parent, x, y, width, height, color::surface);
	lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_set_style_border_width(button, 1, 0);
	lv_obj_set_style_border_color(button, hex(color::border), 0);
	lv_obj_set_style_bg_color(button, hex(color::raised), LV_STATE_PRESSED);
	lv_obj_t* label = makeLabel(button, 0, 0, font, color::text, text);
	lv_obj_center(label);
	if (onClick != nullptr) {
		lv_obj_add_event_cb(button, onClick, LV_EVENT_CLICKED, userData);
	}
	return button;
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

void setHighlighted(lv_obj_t* button, bool highlighted, std::uint32_t accent) {
	lv_obj_set_style_bg_color(button, hex(highlighted ? color::raised : color::surface), 0);
	lv_obj_set_style_border_color(button, hex(highlighted ? accent : color::border), 0);
	lv_obj_set_style_border_width(button, highlighted ? 2 : 1, 0);
}

namespace {
constexpr int pageCount = 3;
constexpr std::uint32_t framePeriodMs = 40;
constexpr std::uint32_t statusPeriodMs = 250;
constexpr std::uint32_t pidPeriodMs = 100;
constexpr std::uint32_t modePeriodMs = 100;

struct NavEntry {
	const char* icon;
	const char* caption;
};
constexpr NavEntry navEntries[pageCount] = {
	{LV_SYMBOL_PLAY, "AUTO"},
	{LV_SYMBOL_CHARGE, "STATS"},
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
int activePage = -1;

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
		lv_obj_set_style_bg_color(navButtons[i], hex(active ? color::raised : color::surface), 0);
		setTextColor(navIcons[i], active ? color::cyan : color::muted);
		setTextColor(navCaptions[i], active ? color::text : color::muted);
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
	if (alert == color::green) {
		lv_obj_add_flag(alertDot, LV_OBJ_FLAG_HIDDEN);
	} else {
		lv_obj_remove_flag(alertDot, LV_OBJ_FLAG_HIDDEN);
		lv_obj_set_style_bg_color(alertDot, hex(alert), 0);
	}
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

void createNavigationRail(lv_obj_t* screen) {
	lv_obj_t* rail = makeBox(screen, pageWidth, 0, railWidth, screenHeight, color::surface, 0);
	constexpr int entryHeight = screenHeight / pageCount;
	for (int i = 0; i < pageCount; ++i) {
		lv_obj_t* button = makeBox(rail, 0, i * entryHeight, railWidth, entryHeight, color::surface, 0);
		lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
		lv_obj_add_event_cb(button, onNavClicked, LV_EVENT_CLICKED,
							reinterpret_cast<void*>(static_cast<std::intptr_t>(i)));
		navButtons[i] = button;
		navMarkers[i] = makeBox(button, 0, 14, 3, entryHeight - 28, color::cyan, 1);

		navIcons[i] = makeLabel(button, 0, 0, &lv_font_montserrat_20, color::muted, navEntries[i].icon);
		lv_obj_align(navIcons[i], LV_ALIGN_CENTER, 0, -9);
		navCaptions[i] = makeLabel(button, 0, 0, &lv_font_montserrat_10, color::muted, navEntries[i].caption);
		lv_obj_align(navCaptions[i], LV_ALIGN_CENTER, 0, 16);
	}
	alertDot = makeBox(navButtons[1], railWidth - 11, 12, 7, 7, color::red, LV_RADIUS_CIRCLE);
	lv_obj_add_flag(alertDot, LV_OBJ_FLAG_HIDDEN);
}
}

void create(Backend& source) {
	backend = &source;

	lv_obj_t* screen = lv_screen_active();
	mainScreen = screen;
	lv_obj_set_style_bg_color(screen, hex(color::background), 0);
	lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
	lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

	tileView = lv_tileview_create(screen);
	lv_obj_set_pos(tileView, 0, 0);
	lv_obj_set_size(tileView, pageWidth, screenHeight);
	lv_obj_set_style_bg_color(tileView, hex(color::background), 0);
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

	createNavigationRail(screen);
	createAutonPage(pages[0], source);
	createDiagnosticsPage(pages[1]);
	createPidPage(pages[2], source);
	showActivePage(0);

	matchScreen = createMatchScreen();
	pageTimers[0] = lv_timer_create(onFrame, framePeriodMs, nullptr);
	pageTimers[1] = lv_timer_create(onStatus, statusPeriodMs, nullptr);
	pageTimers[2] = lv_timer_create(onPid, pidPeriodMs, nullptr);
	lv_timer_create(onMode, modePeriodMs, nullptr);
	onMode(nullptr); // the program may start with a match already running
}
}
