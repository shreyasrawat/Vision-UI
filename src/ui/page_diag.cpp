#include "common.hpp"
#include "trend.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

// Diagnostics: a tab bar over one shared grid of identical cards, so a reading
// looks the same on every tab.

namespace ui {
namespace {
// V5 motors begin limiting current at 55 C. The battery uses the same scale so
// that a temperature colour means the same thing everywhere.
constexpr float warmTemperature = 45;
constexpr float hotTemperature = 55;
constexpr float barMinimum = 20;
constexpr float barMaximum = 70;
constexpr float lowCharge = lowBatteryPercent;
constexpr float mediumCharge = 60;

enum Tab { DriveTab, LiftTab, OdomTab, ImuTab, BatteryTab, tabCount };
constexpr const char* tabNames[tabCount] = {"Drive", "Lift", "Odom", "IMU", "Battery"};

constexpr int margin = 8;
constexpr int gap = 5;
constexpr int tabY = 6;
constexpr int tabHeight = 30;
constexpr int tabWidth = (pageWidth - 2 * margin - (tabCount - 1) * gap) / tabCount;
constexpr int gridY = 61;
constexpr int cardColumns = 2;
constexpr int cardRows = 3;
constexpr int cardsPerTab = cardColumns * cardRows;
constexpr int cardWidth = (pageWidth - 2 * margin - gap) / cardColumns;
constexpr int cardHeight = 54;
constexpr int barWidth = cardWidth - 24;

static_assert(maxLiftMotors <= cardsPerTab && 2 * motorsPerSide <= cardsPerTab,
			  "Each tab shows at most one grid of motors");

struct Card {
	lv_obj_t* box;
	lv_obj_t* accent;
	lv_obj_t* caption;
	lv_obj_t* tag;    // top right, usually the port
	lv_obj_t* value;  // the main reading
	lv_obj_t* detail; // bottom right
	lv_obj_t* track;
	lv_obj_t* bar;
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
MotorTrends leftTrends[motorsPerSide];
MotorTrends rightTrends[motorsPerSide];
MotorTrends liftTrends[maxLiftMotors];
Trend chargeTrend{chargeSpacingMs};

Panel panels[tabCount];
lv_obj_t* summary = nullptr;
lv_obj_t* liftEmpty = nullptr;
int activeTab = DriveTab;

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
	card.accent = makeBox(card.box, 0, 8, 3, cardHeight - 16, color::accent, 1);
	card.caption = makeLabel(card.box, 12, 5, type::caption(), color::muted, "");
	card.tag = makeLabel(card.box, 0, 0, type::caption(), color::muted, "");
	lv_obj_align(card.tag, LV_ALIGN_TOP_RIGHT, -12, 5);
	card.value = makeLabel(card.box, 12, 18, type::reading(), color::text, "--");
	card.detail = makeLabel(card.box, 0, 0, type::body(), color::muted, "");
	lv_obj_align(card.detail, LV_ALIGN_TOP_RIGHT, -12, 26);
	card.track = makeBox(card.box, 12, cardHeight - 7, barWidth, 3, color::border, 1);
	card.bar = makeBox(card.track, 0, 0, 1, 3, color::accent, 1);
	setVisible(card.track, false);
	return card;
}

// The card's hairline edge, tinted when the reading cannot be trusted.
void setEdge(lv_obj_t* box, std::uint32_t value) {
	if (!lv_color_eq(lv_obj_get_style_outline_color(box, LV_PART_MAIN), hex(value))) {
		lv_obj_set_style_outline_color(box, hex(value), 0);
	}
}

// Fills a card. `tint` colours the accent stripe and bar; the value stays white
// unless a different colour is given.
void showCard(Card& card, const char* caption, int port, const char* value, const char* detail,
			  std::uint32_t tint = color::accent, std::uint32_t valueColor = color::text,
			  std::uint32_t detailColor = color::muted) {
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
	setFill(card.accent, tint);
	setVisible(card.track, false);
	setEdge(card.box, color::border);
}

// `fraction` is 0 to 1.
void showBar(Card& card, float fraction, std::uint32_t tint) {
	setVisible(card.track, true);
	const int width = static_cast<int>(barWidth * std::clamp(fraction, 0.02f, 1.0f));
	if (lv_obj_get_style_width(card.bar, LV_PART_MAIN) != width) {
		lv_obj_set_width(card.bar, width);
	}
	setFill(card.bar, tint);
}

void showFault(Card& card, const char* caption, int port) {
	showCard(card, caption, port, "--", LV_SYMBOL_WARNING " Unplugged", color::red, color::red,
			 color::red);
	setEdge(card.box, color::red);
}

std::uint32_t temperatureColor(float temperature) {
	if (temperature >= hotTemperature) {
		return color::red;
	}
	return temperature >= warmTemperature ? color::amber : color::green;
}

// The one way a temperature is drawn.
void showTemperature(Card& card, const char* caption, int port, float temperature,
					 const char* detail) {
	char text[16];
	std::snprintf(text, sizeof(text), "%.0f\xC2\xB0" "C", static_cast<double>(temperature));
	const std::uint32_t tint = temperatureColor(temperature);
	// A healthy reading stays neutral; colour draws the eye only when needed.
	showCard(card, caption, port, text, detail, tint, tint == color::green ? color::text : tint);
	showBar(card, (temperature - barMinimum) / (barMaximum - barMinimum), tint);
}

std::uint32_t chargeColor(float percent) {
	if (percent < lowCharge) {
		return color::red;
	}
	return percent < mediumCharge ? color::amber : color::green;
}

// --------------------------------------------------------------------- alerts
// Green means nothing needs attention.
std::uint32_t worse(std::uint32_t a, std::uint32_t b) {
	if (a == color::red || b == color::red) {
		return color::red;
	}
	return a == color::amber || b == color::amber ? color::amber : color::green;
}

std::uint32_t motorColor(const MotorStatus& motor) {
	return motor.connected ? temperatureColor(motor.temperatureC) : color::red;
}

std::uint32_t tabAlertColor(int tab, const SystemStatus& status) {
	std::uint32_t result = color::green;
	switch (tab) {
		case DriveTab:
			for (int i = 0; i < motorsPerSide; ++i) {
				result = worse(result, worse(motorColor(status.left[i]), motorColor(status.right[i])));
			}
			break;
		case LiftTab:
			for (int i = 0; i < status.liftCount; ++i) {
				result = worse(result, motorColor(status.lift[i]));
			}
			break;
		case OdomTab:
			if (!status.verticalRotation.connected) {
				result = color::red;
			}
			break;
		case ImuTab:
			if (!status.imu.connected) {
				result = color::red;
			} else if (status.imuCalibrating) {
				result = color::amber;
			}
			break;
		case BatteryTab:
			result = temperatureColor(status.batteryTempC);
			if (status.batteryPercent < lowCharge || !status.controllerConnected) {
				result = color::red;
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

void updateDrive(Card* cards, const SystemStatus& status) {
	const MotorStatus* motors[2 * motorsPerSide];
	for (int i = 0; i < motorsPerSide; ++i) {
		// Cards run left to right, so each side of the robot keeps its own column.
		showMotor(cards[i * cardColumns], "LEFT", i + 1, status.left[i], leftTrends[i]);
		showMotor(cards[i * cardColumns + 1], "RIGHT", i + 1, status.right[i], rightTrends[i]);
		motors[i] = &status.left[i];
		motors[motorsPerSide + i] = &status.right[i];
	}
	summarizeMotors(motors, 2 * motorsPerSide, tabAlertColor(DriveTab, status));
}

void updateLift(Card* cards, const SystemStatus& status) {
	const MotorStatus* motors[maxLiftMotors];
	for (int i = 0; i < cardsPerTab; ++i) {
		const bool used = i < status.liftCount;
		setVisible(cards[i].box, used);
		if (used) {
			showMotor(cards[i], "LIFT", i + 1, status.lift[i], liftTrends[i]);
			motors[i] = &status.lift[i];
		}
	}
	setVisible(liftEmpty, status.liftCount == 0);
	if (status.liftCount == 0) {
		say("No lift motors", color::muted);
	} else {
		summarizeMotors(motors, status.liftCount, tabAlertColor(LiftTab, status));
	}
}

void showPod(Card& card, const char* caption, const SensorStatus& sensor) {
	if (!sensor.connected) {
		showFault(card, caption, sensor.port);
		return;
	}
	char text[24];
	std::snprintf(text, sizeof(text), "%.0f\xC2\xB0", static_cast<double>(sensor.positionDeg));
	showCard(card, caption, sensor.port, text, LV_SYMBOL_OK " Connected", color::green,
			 color::text, color::green);
}

void showNumber(Card& card, const char* caption, int port, const char* format, float value,
				const char* detail) {
	char text[24];
	std::snprintf(text, sizeof(text), format, static_cast<double>(value));
	showCard(card, caption, port, text, detail);
}

void updateOdom(Card* cards, const SystemStatus& status) {
	showNumber(cards[0], "POSITION X", 0, "%.1f", status.x, "inches");
	showNumber(cards[1], "POSITION Y", 0, "%.1f", status.y, "inches");
	showNumber(cards[2], "HEADING", 0, "%.1f\xC2\xB0", status.heading, "odometry");
	setVisible(cards[3].box, false);
	showPod(cards[4], "VERTICAL POD", status.verticalRotation);
	setVisible(cards[5].box, false);
	// Position and heading come from the IMU, so say when it cannot be trusted.
	if (!status.imu.connected || status.imuCalibrating) {
		const std::uint32_t tint = status.imu.connected ? color::amber : color::red;
		for (int i = 0; i < 3; ++i) {
			setText(cards[i].detail, status.imu.connected ? "calibrating" : "no IMU");
			setTextColor(cards[i].detail, tint);
			setTextColor(cards[i].value, color::muted);
			setFill(cards[i].accent, tint);
		}
	}
	if (!status.verticalRotation.connected) {
		say("Vertical tracking pod unplugged", color::red);
	} else if (!status.imu.connected) {
		say("IMU unplugged: position unreliable", color::red);
	} else if (status.imuCalibrating) {
		say("Calibrating: keep the robot still", color::amber);
	} else {
		say("Vertical tracking pod connected", color::green);
	}
}

void updateImu(Card* cards, const SystemStatus& status) {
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
			showCard(card, readings[i].caption, 0, "--", "", tint, color::muted);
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
			 charge == color::green ? color::text : charge);
	showBar(cards[0], status.batteryPercent / 100, charge);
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
			 online ? color::green : color::red, online ? color::green : color::red);
	if (online && status.controllerBatteryPercent >= 0) {
		const float percent = status.controllerBatteryPercent;
		std::snprintf(text, sizeof(text), "%.0f%%", static_cast<double>(percent));
		showCard(cards[5], "CONTROLLER CHARGE", 0, text, "", chargeColor(percent),
				 chargeColor(percent) == color::green ? color::text : chargeColor(percent));
		showBar(cards[5], percent / 100, chargeColor(percent));
	} else {
		showCard(cards[5], "CONTROLLER CHARGE", 0, "--", "", color::muted, color::muted);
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
	for (int i = 0; i < motorsPerSide; ++i) {
		record(leftTrends[i], status.left[i], now);
		record(rightTrends[i], status.right[i], now);
	}
	for (int i = 0; i < status.liftCount; ++i) {
		record(liftTrends[i], status.lift[i], now);
	}
	chargeTrend.add(now, status.batteryPercent);
}

SystemStatus latest;
bool hasStatus = false;

void refresh() {
	if (!hasStatus) {
		return;
	}
	for (int tab = 0; tab < tabCount; ++tab) {
		const std::uint32_t alert = tabAlertColor(tab, latest);
		setVisible(panels[tab].dot, alert != color::green);
		setFill(panels[tab].dot, alert);
	}
	Card* cards = panels[activeTab].cards;
	switch (activeTab) {
		case DriveTab: updateDrive(cards, latest); break;
		case LiftTab: updateLift(cards, latest); break;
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
		setTextColor(panels[i].label, active ? color::text : color::muted);
		setVisible(panels[i].root, active);
	}
	refresh();
}

void onTabClicked(lv_event_t* event) {
	showTab(static_cast<int>(reinterpret_cast<std::intptr_t>(lv_event_get_user_data(event))));
}
}

std::uint32_t diagnosticsAlertColor(const SystemStatus& status) {
	std::uint32_t result = color::green;
	for (int tab = 0; tab < tabCount; ++tab) {
		result = worse(result, tabAlertColor(tab, status));
	}
	return result;
}

void createDiagnosticsPage(lv_obj_t* page) {
	constexpr int gridHeight = cardRows * cardHeight + (cardRows - 1) * gap;
	for (int i = 0; i < tabCount; ++i) {
		Panel& panel = panels[i];
		panel.button = makeButton(page, margin + i * (tabWidth + gap), tabY, tabWidth, tabHeight,
								  tabNames[i], type::body(), onTabClicked,
								  reinterpret_cast<void*>(static_cast<std::intptr_t>(i)));
		panel.label = lv_obj_get_child(panel.button, 0);
		panel.dot = makeBox(panel.button, 0, 0, 6, 6, color::red, LV_RADIUS_CIRCLE);
		lv_obj_align(panel.dot, LV_ALIGN_TOP_RIGHT, -3, 3);
		setVisible(panel.dot, false);

		panel.root = makeBox(page, 0, gridY, pageWidth, gridHeight, color::background, 0);
		for (int card = 0; card < cardsPerTab; ++card) {
			panel.cards[card] = createCard(panel.root, card % cardColumns, card / cardColumns);
		}
	}

	liftEmpty = makeBox(panels[LiftTab].root, margin, 0, pageWidth - 2 * margin, gridHeight);
	lv_obj_t* title = makeLabel(liftEmpty, 0, 0, type::number(), color::text,
								"No lift motors set up");
	lv_obj_align(title, LV_ALIGN_CENTER, 0, -12);
	lv_obj_t* hint = makeLabel(liftEmpty, 0, 0, type::body(), color::muted,
							   "Add a lift motor group in src/main.cpp");
	lv_obj_align(hint, LV_ALIGN_CENTER, 0, 14);

	summary = makeLabel(page, margin + 2, 42, type::body(), color::muted, "");
	showTab(DriveTab);
}

void updateDiagnosticsPage(const SystemStatus& status) {
	latest = status;
	hasStatus = true;
	recordHistory(status);
	refresh();
}
}
