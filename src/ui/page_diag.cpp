#include "common.hpp"
#include "trend.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

// Diagnostics: a tab bar over one shared grid of identical cards, so a reading
// looks the same on every tab.

namespace ui {
namespace {
// V5 motors begin limiting current at 55 C. The battery uses the same scale so
// that a temperature colour means the same thing everywhere.
constexpr float warmTemperature = 45;
constexpr float hotTemperature = 55;
constexpr float lowCharge = lowBatteryPercent;
constexpr float mediumCharge = 60;

// LiftTab is shared by the mechanisms without their own; OwnTab onwards are
// the ones that have one, and stay hidden until a mechanism asks for it.
enum Tab {
	DriveTab, LiftTab, OwnTab, OdomTab = OwnTab + maxOwnTabs, ImuTab, BatteryTab, tabCount
};
// Titles of the shared and own tabs come from the robot.
constexpr const char* tabNames[tabCount] = {"Drive", "Lift", "", "", "Odom", "IMU", "Battery"};
static_assert(maxOwnTabs == 2, "Add a title above for each own tab");

constexpr int margin = 8;
constexpr int gap = 5;
constexpr int tabY = 6;
constexpr int tabHeight = 30;
constexpr int gridY = 61;
constexpr int cardColumns = 2;
constexpr int cardRows = 3;
constexpr int cardsPerTab = cardColumns * cardRows;
constexpr int cardWidth = (pageWidth - 2 * margin - gap) / cardColumns;
constexpr int cardHeight = 54;

static_assert(motorsPerPage == cardRows && cardColumns == 2,
			  "The Drive tab shows one row per motor pair");

struct Card {
	lv_obj_t* box;
	lv_obj_t* mark;   // shown only for a warning or fault
	lv_obj_t* caption;
	lv_obj_t* tag;    // top right, usually the port
	lv_obj_t* value;  // the main reading
	lv_obj_t* detail; // bottom right
};

struct Panel {
	lv_obj_t* button;
	lv_obj_t* label;
	lv_obj_t* dot;
	lv_obj_t* root;
	Card cards[cardsPerTab];
};

// Motor temperatures are compared over the last two minutes, battery charge
// over the last five. V5 motors report temperature in 5 degree steps.
constexpr std::uint32_t temperatureSpacingMs = 12000;
constexpr std::uint32_t chargeSpacingMs = 30000;
constexpr float temperatureStep = 5;
constexpr float notableChargeDrop = 2;

struct MotorTrends {
	Trend temperature{temperatureSpacingMs};
};
MotorTrends leftTrends[maxMotorsPerSide];
MotorTrends rightTrends[maxMotorsPerSide];
MotorTrends mechanismTrends[maxMechanismMotors];
Trend chargeTrend{chargeSpacingMs};

Panel panels[tabCount];
lv_obj_t* summary = nullptr;
lv_obj_t* liftEmpty = nullptr;
lv_obj_t* imuEmpty = nullptr;
int activeTab = DriveTab;
// Which group of motors each tab is showing, when there are more than one screenful.
int pages[tabCount] = {};
int tabWidth = 0; // depends on how many tabs are shown

void setFill(lv_obj_t* object, std::uint32_t value) {
	if (!lv_color_eq(lv_obj_get_style_bg_color(object, LV_PART_MAIN), hex(value))) {
		lv_obj_set_style_bg_color(object, hex(value), 0);
	}
}

void setVisible(lv_obj_t* object, bool visible) {
	if (visible) {
		lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
	} else {
		lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
	}
}

// ------------------------------------------------------------------- the card
Card createCard(lv_obj_t* parent, int column, int row) {
	Card card;
	card.box = makeBox(parent, margin + column * (cardWidth + gap),
					   row * (cardHeight + gap), cardWidth, cardHeight);
	card.mark = makeBox(card.box, 4, 9, 4, 4, color.amber, LV_RADIUS_CIRCLE);
	card.caption = makeLabel(card.box, 12, 5, type::caption(), color.muted, "");
	card.tag = makeLabel(card.box, 0, 0, type::caption(), color.muted, "");
	lv_obj_align(card.tag, LV_ALIGN_TOP_RIGHT, -12, 5);
	card.value = makeLabel(card.box, 12, 18, type::reading(), color.text, "--");
	card.detail = makeLabel(card.box, 0, 0, type::body(), color.muted, "");
	lv_obj_align(card.detail, LV_ALIGN_TOP_RIGHT, -12, 26);
	setVisible(card.mark, false);
	return card;
}

// The card's hairline edge, tinted when the reading cannot be trusted.
void setEdge(lv_obj_t* box, std::uint32_t value) {
	if (!lv_color_eq(lv_obj_get_style_outline_color(box, LV_PART_MAIN), hex(value))) {
		lv_obj_set_style_outline_color(box, hex(value), 0);
	}
}

// Marks a card whose reading is amber or red; other tints show nothing.
void setMark(Card& card, std::uint32_t tint) {
	setVisible(card.mark, tint == color.amber || tint == color.red);
	setFill(card.mark, tint);
}

// Fills a card. `tint` is the state of the reading; the value keeps the normal text
// colour unless a different one is given.
void showCard(Card& card, const char* caption, int port, const char* value, const char* detail,
			  std::uint32_t tint = color.text, std::uint32_t valueColor = color.text,
			  std::uint32_t detailColor = color.muted) {
	char tag[8] = "";
	if (port > 0) {
		std::snprintf(tag, sizeof(tag), "P%d", port);
	}
	setText(card.caption, caption);
	setText(card.tag, tag);
	setText(card.value, value);
	setText(card.detail, detail);
	setTextColor(card.value, valueColor);
	setTextColor(card.detail, detailColor);
	setMark(card, tint);
	setEdge(card.box, color.border);
}

void showFault(Card& card, const char* caption, int port) {
	showCard(card, caption, port, "--", LV_SYMBOL_WARNING " Unplugged", color.red, color.red,
			 color.red);
	setEdge(card.box, color.red);
}

std::uint32_t temperatureColor(float temperature) {
	if (temperature >= hotTemperature) {
		return color.red;
	}
	return temperature >= warmTemperature ? color.amber : color.green;
}

// The one way a temperature is drawn.
void showTemperature(Card& card, const char* caption, int port, float temperature,
					 const char* detail) {
	char text[16];
	std::snprintf(text, sizeof(text), "%.0f\xC2\xB0" "C", static_cast<double>(temperature));
	const std::uint32_t tint = temperatureColor(temperature);
	// A healthy reading stays neutral; colour draws the eye only when needed.
	showCard(card, caption, port, text, detail, tint, tint == color.green ? color.text : tint);
}

std::uint32_t chargeColor(float percent) {
	if (percent < lowCharge) {
		return color.red;
	}
	return percent < mediumCharge ? color.amber : color.green;
}

// --------------------------------------------------------------------- alerts
// Green means nothing needs attention.
std::uint32_t worse(std::uint32_t a, std::uint32_t b) {
	if (a == color.red || b == color.red) {
		return color.red;
	}
	return a == color.amber || b == color.amber ? color.amber : color.green;
}

std::uint32_t motorColor(const MotorStatus& motor) {
	return motor.connected ? temperatureColor(motor.temperatureC) : color.red;
}

bool isMechanismTab(int tab) {
	return tab >= LiftTab && tab < OdomTab;
}

// The indices of the mechanism motors a tab shows. Returns how many.
int motorsOnTab(int tab, const SystemStatus& status, int (&indices)[maxMechanismMotors]) {
	const int own = tab == LiftTab ? -1 : tab - OwnTab;
	int count = 0;
	for (int i = 0; i < status.mechanismMotorCount; ++i) {
		if (status.mechanismOwnTab[i] == own) {
			indices[count++] = i;
		}
	}
	return count;
}

// The shared tab is dropped once every motor mechanism has a tab of its own.
bool tabShown(int tab, const SystemStatus& status) {
	if (tab == LiftTab) {
		int indices[maxMechanismMotors];
		return status.ownTabCount == 0 || motorsOnTab(tab, status, indices) > 0;
	}
	return !isMechanismTab(tab) || tab - OwnTab < status.ownTabCount;
}

std::uint32_t tabAlertColor(int tab, const SystemStatus& status) {
	std::uint32_t result = color.green;
	switch (tab) {
		case DriveTab:
			for (int i = 0; i < status.leftCount; ++i) {
				result = worse(result, motorColor(status.left[i]));
			}
			for (int i = 0; i < status.rightCount; ++i) {
				result = worse(result, motorColor(status.right[i]));
			}
			break;
		case LiftTab:
		case OwnTab:
		case OwnTab + 1: {
			int indices[maxMechanismMotors];
			const int count = motorsOnTab(tab, status, indices);
			for (int i = 0; i < count; ++i) {
				result = worse(result, motorColor(status.mechanism[indices[i]]));
			}
			break;
		}
		case OdomTab:
			for (int i = 0; i < maxPods; ++i) {
				if (status.hasPod[i] && !status.pods[i].connected) {
					result = color.red;
				}
			}
			break;
		case ImuTab:
			if (!status.hasImu) {
				break;
			}
			if (!status.imu.connected) {
				result = color.red;
			} else if (status.imuCalibrating) {
				result = color.amber;
			}
			break;
		case BatteryTab:
			result = temperatureColor(status.batteryTempC);
			if (status.batteryPercent < lowCharge || !status.controllerConnected) {
				result = color.red;
			}
			break;
	}
	return result;
}

// ----------------------------------------------------------------------- tabs
void showMotor(Card& card, const char* group, int number, const MotorStatus& motor,
			   const MotorTrends& trends) {
	char caption[24];
	std::snprintf(caption, sizeof(caption), "%s %d", group, number);
	if (!motor.connected) {
		showFault(card, caption, motor.port);
		return;
	}
	char detail[32];
	std::snprintf(detail, sizeof(detail), "%.1f A   %.0f rpm",
				  static_cast<double>(motor.currentA), static_cast<double>(motor.rpm));
	showTemperature(card, caption, motor.port, motor.temperatureC, detail);
	// Beside the port: how far the temperature has moved recently.
	const float change = trends.temperature.change(motor.temperatureC);
	if (std::fabs(change) >= temperatureStep) {
		char tag[32];
		std::snprintf(tag, sizeof(tag), "%s %.0f\xC2\xB0   P%d",
					  change > 0 ? LV_SYMBOL_UP : LV_SYMBOL_DOWN,
					  static_cast<double>(std::fabs(change)), motor.port);
		setText(card.tag, tag);
	}
}

void summarizeMotors(const MotorStatus* const* motors, int count, std::uint32_t tint) {
	float hottest = 0;
	int unplugged = 0;
	for (int i = 0; i < count; ++i) {
		if (!motors[i]->connected) {
			++unplugged;
		} else {
			hottest = std::max(hottest, motors[i]->temperatureC);
		}
	}
	char text[48];
	if (unplugged > 0) {
		std::snprintf(text, sizeof(text), "%d motor%s unplugged", unplugged,
					  unplugged == 1 ? "" : "s");
	} else {
		std::snprintf(text, sizeof(text), "Hottest motor %.0f\xC2\xB0" "C",
					  static_cast<double>(hottest));
	}
	setText(summary, text);
	setTextColor(summary, tint);
}

void say(const char* text, std::uint32_t tint) {
	setText(summary, text);
	setTextColor(summary, tint);
}

// Pages needed to show `count` items, `perPage` at a time.
int pageCountFor(int count, int perPage) {
	return count <= perPage ? 1 : (count + perPage - 1) / perPage;
}

// Puts a tab's alert dot just after its title, clear of the button's edge.
void placeDot(Panel& panel) {
	lv_obj_update_layout(panel.button);
	const int textEnd = (tabWidth + lv_obj_get_width(panel.label)) / 2;
	lv_obj_align(panel.dot, LV_ALIGN_TOP_LEFT, std::min(textEnd + 1, tabWidth - 8), 7);
}

// A tab with several pages says which one is showing.
void setTabTitle(int tab, const char* title, int page, int pages) {
	char text[24];
	if (pages > 1) {
		std::snprintf(text, sizeof(text), "%.*s %d/%d", tabWidth < 70 ? 3 : 7, title,
					  page + 1, pages);
	} else {
		std::snprintf(text, sizeof(text), "%.*s", tabWidth < 70 ? 7 : 10, title);
	}
	if (std::strcmp(lv_label_get_text(panels[tab].label), text) != 0) {
		lv_label_set_text(panels[tab].label, text);
		lv_obj_center(panels[tab].label);
		placeDot(panels[tab]);
	}
}

int drivePages(const SystemStatus& status) {
	return pageCountFor(std::max(status.leftCount, status.rightCount), motorsPerPage);
}

void updateDrive(Card* cards, const SystemStatus& status) {
	const MotorStatus* motors[2 * maxMotorsPerSide];
	int count = 0;
	for (int i = 0; i < status.leftCount; ++i) {
		motors[count++] = &status.left[i];
	}
	for (int i = 0; i < status.rightCount; ++i) {
		motors[count++] = &status.right[i];
	}
	for (int row = 0; row < motorsPerPage; ++row) {
		const int i = pages[DriveTab] * motorsPerPage + row;
		// Cards run left to right, so each side of the robot keeps its own column.
		Card& left = cards[row * cardColumns];
		Card& right = cards[row * cardColumns + 1];
		setVisible(left.box, i < status.leftCount);
		setVisible(right.box, i < status.rightCount);
		if (i < status.leftCount) {
			showMotor(left, "LEFT", i + 1, status.left[i], leftTrends[i]);
		}
		if (i < status.rightCount) {
			showMotor(right, "RIGHT", i + 1, status.right[i], rightTrends[i]);
		}
	}
	summarizeMotors(motors, count, tabAlertColor(DriveTab, status));
}

void updateMechanisms(int tab, Card* cards, const SystemStatus& status) {
	int indices[maxMechanismMotors];
	const int count = motorsOnTab(tab, status, indices);
	const MotorStatus* motors[maxMechanismMotors];
	for (int i = 0; i < count; ++i) {
		motors[i] = &status.mechanism[indices[i]];
	}
	for (int slot = 0; slot < cardsPerTab; ++slot) {
		const int i = pages[tab] * cardsPerTab + slot;
		setVisible(cards[slot].box, i < count);
		if (i < count) {
			const int motor = indices[i];
			char name[16];
			std::snprintf(name, sizeof(name), "%.15s", status.mechanismName[motor]);
			for (char& letter : name) {
				letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
			}
			showMotor(cards[slot], name, status.mechanismNumber[motor], status.mechanism[motor],
					  mechanismTrends[motor]);
		}
	}
	if (tab == LiftTab) {
		setVisible(liftEmpty, count == 0);
	}
	if (count == 0) {
		say("No lift motors", color.muted);
	} else {
		summarizeMotors(motors, count, tabAlertColor(tab, status));
	}
}

void showPod(Card& card, const char* caption, const SensorStatus& sensor) {
	if (!sensor.connected) {
		showFault(card, caption, sensor.port);
		return;
	}
	char text[24];
	std::snprintf(text, sizeof(text), "%.0f\xC2\xB0", static_cast<double>(sensor.positionDeg));
	showCard(card, caption, sensor.port, text, LV_SYMBOL_OK " Connected", color.green,
			 color.text, color.green);
}

void showNumber(Card& card, const char* caption, int port, const char* format, float value,
				const char* detail) {
	char text[24];
	std::snprintf(text, sizeof(text), format, static_cast<double>(value));
	showCard(card, caption, port, text, detail);
}

// Which card each tracking wheel uses: vertical, second vertical, horizontal,
// second horizontal. -1: no card left for it (the summary still reports it).
void placePods(const SystemStatus& status, int (&slots)[maxPods]) {
	constexpr int order[] = {4, 5, 3};
	int used = 0;
	// The first vertical and horizontal wheels get the first places.
	for (int index : {0, 2, 1, 3}) {
		slots[index] = status.hasPod[index] && used < 3 ? order[used++] : -1;
	}
}

void updateOdom(Card* cards, const SystemStatus& status) {
	showNumber(cards[0], "POSITION X", 0, "%.1f", status.x, "inches");
	showNumber(cards[1], "POSITION Y", 0, "%.1f", status.y, "inches");
	showNumber(cards[2], "HEADING", 0, "%.1f\xC2\xB0", status.heading, "odometry");

	for (int slot = 3; slot < cardsPerTab; ++slot) {
		setVisible(cards[slot].box, false);
	}
	int slots[maxPods];
	placePods(status, slots);
	constexpr const char* names[maxPods] = {"VERTICAL POD", "VERTICAL POD 2", "HORIZONTAL POD",
											"HORIZONTAL POD 2"};
	int pods = 0;
	int unplugged = -1;
	for (int i = 0; i < maxPods; ++i) {
		if (!status.hasPod[i]) {
			continue;
		}
		++pods;
		if (!status.pods[i].connected && unplugged < 0) {
			unplugged = i;
		}
		if (slots[i] >= 0) {
			setVisible(cards[slots[i]].box, true);
			showPod(cards[slots[i]], names[i], status.pods[i]);
		}
	}

	const bool imuBad = status.hasImu && (!status.imu.connected || status.imuCalibrating);
	// Position and heading come from the IMU, so say when it cannot be trusted.
	if (imuBad) {
		const std::uint32_t tint = status.imu.connected ? color.amber : color.red;
		for (int i = 0; i < 3; ++i) {
			setText(cards[i].detail, status.imu.connected ? "calibrating" : "no IMU");
			setTextColor(cards[i].detail, tint);
			setTextColor(cards[i].value, color.muted);
			setMark(cards[i], tint);
		}
	}
	if (unplugged >= 0) {
		say(unplugged < 2 ? "Vertical tracking pod unplugged" : "Horizontal tracking pod unplugged",
			color.red);
	} else if (imuBad && !status.imu.connected) {
		say("IMU unplugged: position unreliable", color.red);
	} else if (imuBad) {
		say("Calibrating: keep the robot still", color.amber);
	} else if (pods == 0) {
		say("No tracking pods: using drive motors", color.muted);
	} else if (pods == 1 && status.hasPod[0]) {
		say("Vertical tracking pod connected", color.green);
	} else {
		say("Tracking pods connected", color.green);
	}
}

void updateImu(Card* cards, const SystemStatus& status) {
	setVisible(imuEmpty, !status.hasImu);
	setVisible(cards[0].box, status.hasImu);
	for (int i = 2; i < cardsPerTab; ++i) {
		setVisible(cards[i].box, status.hasImu);
	}
	if (!status.hasImu) {
		setVisible(cards[1].box, false);
		say("No IMU", color.muted);
		return;
	}
	const SensorStatus& imu = status.imu;
	const char* state = !imu.connected ? "Unplugged"
		: status.imuCalibrating ? "Calibrating" : "Ready";
	const std::uint32_t tint = tabAlertColor(ImuTab, status);
	showCard(cards[0], "STATUS", imu.port, state, "", tint, tint);

	const bool readable = imu.connected && !status.imuCalibrating;
	const struct {
		const char* caption;
		float value;
		const char* detail;
	} readings[] = {
		{"HEADING", status.imuHeading, "0 to 360"},
		{"TOTAL ROTATION", status.imuRotation, "unwrapped"},
		{"PITCH", status.imuPitch, "front / back"},
		{"ROLL", status.imuRoll, "side to side"},
	};
	// Slot 1 stays empty so the paired readings sit side by side.
	setVisible(cards[1].box, false);
	for (int i = 0; i < 4; ++i) {
		Card& card = cards[2 + i];
		if (readable) {
			showNumber(card, readings[i].caption, 0, "%.1f\xC2\xB0", readings[i].value,
					   readings[i].detail);
		} else {
			showCard(card, readings[i].caption, 0, "--", "", tint, color.muted);
		}
	}
	say(!imu.connected ? "IMU unplugged"
		: status.imuCalibrating ? "Keep the robot still" : "IMU ready", tint);
}

void updateBattery(Card* cards, const SystemStatus& status) {
	char text[24];
	const std::uint32_t charge = chargeColor(status.batteryPercent);
	std::snprintf(text, sizeof(text), "%.0f%%", static_cast<double>(status.batteryPercent));
	showCard(cards[0], "ROBOT CHARGE", 0, text, "", charge,
			 charge == color.green ? color.text : charge);
	const float drop = -chargeTrend.change(status.batteryPercent);
	const std::uint32_t minutes = chargeTrend.age(lv_tick_get()) / 60000;
	if (drop >= notableChargeDrop && minutes >= 1) {
		std::snprintf(text, sizeof(text), "-%.0f%% in %u min", static_cast<double>(drop),
					  static_cast<unsigned>(minutes));
		setText(cards[0].detail, text);
	}
	showTemperature(cards[1], "BATTERY TEMPERATURE", 0, status.batteryTempC, "");
	showNumber(cards[2], "VOLTAGE", 0, "%.1f V", status.batteryVolts, "");
	setVisible(cards[3].box, false);

	const bool online = status.controllerConnected;
	showCard(cards[4], "CONTROLLER", 0, online ? "Online" : "Offline", "",
			 online ? color.green : color.red, online ? color.green : color.red);
	if (online && status.controllerBatteryPercent >= 0) {
		const float percent = status.controllerBatteryPercent;
		std::snprintf(text, sizeof(text), "%.0f%%", static_cast<double>(percent));
		showCard(cards[5], "CONTROLLER CHARGE", 0, text, "", chargeColor(percent),
				 chargeColor(percent) == color.green ? color.text : chargeColor(percent));
	} else {
		showCard(cards[5], "CONTROLLER CHARGE", 0, "--", "", color.muted, color.muted);
	}

	const std::uint32_t tint = tabAlertColor(BatteryTab, status);
	say(status.batteryPercent < lowCharge ? "Robot battery low"
		: !online ? "Controller offline"
		: status.batteryTempC >= warmTemperature ? "Robot battery warm" : "Power OK", tint);
}

void record(MotorTrends& trends, const MotorStatus& motor, std::uint32_t now) {
	if (motor.connected) {
		trends.temperature.add(now, motor.temperatureC);
	} else {
		trends.temperature.clear();
	}
}

void recordHistory(const SystemStatus& status) {
	const std::uint32_t now = lv_tick_get();
	for (int i = 0; i < status.leftCount; ++i) {
		record(leftTrends[i], status.left[i], now);
	}
	for (int i = 0; i < status.rightCount; ++i) {
		record(rightTrends[i], status.right[i], now);
	}
	for (int i = 0; i < status.mechanismMotorCount; ++i) {
		record(mechanismTrends[i], status.mechanism[i], now);
	}
	chargeTrend.add(now, status.batteryPercent);
}

SystemStatus latest;
bool hasStatus = false;

// Shares the tab bar between the tabs this robot has.
void layoutTabs(const SystemStatus& status) {
	int shown = 0;
	for (int tab = 0; tab < tabCount; ++tab) {
		shown += tabShown(tab, status) ? 1 : 0;
	}
	const int width = (pageWidth - 2 * margin - (shown - 1) * gap) / shown;
	const bool resized = width != tabWidth;
	tabWidth = width;
	int x = margin;
	for (int tab = 0; tab < tabCount; ++tab) {
		Panel& panel = panels[tab];
		const bool visible = tabShown(tab, status);
		setVisible(panel.button, visible);
		if (!visible) {
			continue;
		}
		lv_obj_set_pos(panel.button, x, tabY);
		lv_obj_set_width(panel.button, width);
		x += width + gap;
		if (resized) {
			lv_obj_center(panel.label);
			placeDot(panel);
		}
	}
}

int tabPages(int tab, const SystemStatus& status) {
	if (tab == DriveTab) {
		return drivePages(status);
	}
	if (!isMechanismTab(tab)) {
		return 1;
	}
	int indices[maxMechanismMotors];
	return pageCountFor(motorsOnTab(tab, status, indices), cardsPerTab);
}

const char* tabTitle(int tab, const SystemStatus& status) {
	if (tab == LiftTab) {
		return status.mechanismTab;
	}
	if (isMechanismTab(tab)) {
		return status.ownTabName[tab - OwnTab];
	}
	return tabNames[tab];
}

void showTab(int index);

void refresh() {
	if (!hasStatus) {
		return;
	}
	if (!tabShown(activeTab, latest)) {
		showTab(DriveTab);
		return;
	}
	layoutTabs(latest);
	for (int tab = 0; tab < tabCount; ++tab) {
		if (!tabShown(tab, latest)) {
			continue;
		}
		const std::uint32_t alert = tabAlertColor(tab, latest);
		setVisible(panels[tab].dot, alert != color.green);
		setFill(panels[tab].dot, alert);
		const int count = tabPages(tab, latest);
		pages[tab] %= count;
		setTabTitle(tab, tabTitle(tab, latest), pages[tab], count);
	}
	Card* cards = panels[activeTab].cards;
	switch (activeTab) {
		case DriveTab: updateDrive(cards, latest); break;
		case LiftTab:
		case OwnTab:
		case OwnTab + 1: updateMechanisms(activeTab, cards, latest); break;
		case OdomTab: updateOdom(cards, latest); break;
		case ImuTab: updateImu(cards, latest); break;
		case BatteryTab: updateBattery(cards, latest); break;
	}
}

void showTab(int index) {
	activeTab = index;
	for (int i = 0; i < tabCount; ++i) {
		const bool active = i == index;
		setHighlighted(panels[i].button, active);
		setTextColor(panels[i].label, active ? color.onSelected : color.muted);
		setVisible(panels[i].root, active);
	}
	refresh();
}

void onTabClicked(lv_event_t* event) {
	const int index =
		static_cast<int>(reinterpret_cast<std::intptr_t>(lv_event_get_user_data(event)));
	// Tapping the open tab again moves to its next page; refresh() wraps around.
	if (index == activeTab) {
		++pages[index];
	}
	showTab(index);
}
}

std::uint32_t diagnosticsAlertColor(const SystemStatus& status) {
	std::uint32_t result = color.green;
	for (int tab = 0; tab < tabCount; ++tab) {
		result = worse(result, tabAlertColor(tab, status));
	}
	return result;
}

void createDiagnosticsPage(lv_obj_t* page) {
	constexpr int gridHeight = cardRows * cardHeight + (cardRows - 1) * gap;
	// Until the first status arrives, lay out the tabs every robot has.
	tabWidth = (pageWidth - 2 * margin - 4 * gap) / 5;
	for (int i = 0; i < tabCount; ++i) {
		Panel& panel = panels[i];
		panel.button = makeButton(page, margin + i * (tabWidth + gap), tabY, tabWidth, tabHeight,
								  tabNames[i], type::body(), onTabClicked,
								  reinterpret_cast<void*>(static_cast<std::intptr_t>(i)));
		panel.label = lv_obj_get_child(panel.button, 0);
		panel.dot = makeBox(panel.button, 0, 0, 6, 6, color.red, LV_RADIUS_CIRCLE);
		placeDot(panel);
		setVisible(panel.dot, false);
		setVisible(panel.button, !isMechanismTab(i) || i == LiftTab);

		panel.root = makeBox(page, 0, gridY, pageWidth, gridHeight, color.background, 0);
		for (int card = 0; card < cardsPerTab; ++card) {
			panel.cards[card] = createCard(panel.root, card % cardColumns, card / cardColumns);
		}
	}

	liftEmpty = makeBox(panels[LiftTab].root, margin, 0, pageWidth - 2 * margin, gridHeight);
	lv_obj_t* title = makeLabel(liftEmpty, 0, 0, type::number(), color.text,
								"No lift motors set up");
	lv_obj_align(title, LV_ALIGN_CENTER, 0, -12);
	lv_obj_t* hint = makeLabel(liftEmpty, 0, 0, type::body(), color.muted,
							   "Add a lift motor group in src/main.cpp");
	lv_obj_align(hint, LV_ALIGN_CENTER, 0, 14);

	imuEmpty = makeBox(panels[ImuTab].root, margin, 0, pageWidth - 2 * margin, gridHeight);
	lv_obj_t* imuTitle = makeLabel(imuEmpty, 0, 0, type::number(), color.text, "No IMU set up");
	lv_obj_align(imuTitle, LV_ALIGN_CENTER, 0, -12);
	lv_obj_t* imuHint = makeLabel(imuEmpty, 0, 0, type::body(), color.muted,
								  "Set HAS_IMU in src/main.cpp if you add one");
	lv_obj_align(imuHint, LV_ALIGN_CENTER, 0, 14);
	setVisible(imuEmpty, false);

	summary = makeLabel(page, margin + 2, 42, type::body(), color.muted, "");
	if (hasStatus) {
		tabWidth = 0; // new buttons: lay them out again
	}
	showTab(activeTab); // the open tab survives a theme change
}

void updateDiagnosticsPage(const SystemStatus& status) {
	latest = status;
	hasStatus = true;
	recordHistory(status);
	refresh();
}
}
