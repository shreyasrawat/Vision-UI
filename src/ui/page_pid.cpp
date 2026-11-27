#include "common.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace ui {
namespace {
constexpr int chartX = 8;
constexpr int chartY = 76;
constexpr int chartWidth = pageWidth - 16;
constexpr int chartHeight = 124;
// Plot area inside the chart card.
constexpr int plotLeft = 34;
constexpr int plotTop = 18;
constexpr int plotRight = chartWidth - 10;
constexpr int plotBottom = chartHeight - 16;

Backend* backend = nullptr;
const PidView* latest = nullptr;
std::uint32_t shownRevision = 0;
bool shownOnce = false;

lv_obj_t* loopButtons[loopCount];
lv_obj_t* tunerButton = nullptr;
lv_obj_t* tunerLabel = nullptr;
lv_obj_t* gainBoxes[3];
lv_obj_t* gainValues[3];
lv_obj_t* stepValue = nullptr;
lv_obj_t* chart = nullptr;
lv_obj_t* emptyNote = nullptr;
lv_obj_t* metricValues[3];
lv_obj_t* message = nullptr;

// Rounds up to 1, 2 or 5 times a power of ten for readable axis labels.
float niceStep(float range, int divisions) {
	const float raw = range / divisions;
	const float magnitude = std::pow(10.0f, std::floor(std::log10(raw)));
	const float normalized = raw / magnitude;
	return magnitude * (normalized <= 1 ? 1 : normalized <= 2 ? 2 : normalized <= 5 ? 5 : 10);
}

void drawSegment(lv_layer_t* layer, int x0, int y0, int x1, int y1, std::uint32_t value,
				 int width) {
	lv_draw_line_dsc_t line;
	lv_draw_line_dsc_init(&line);
	line.p1.x = x0;
	line.p1.y = y0;
	line.p2.x = x1;
	line.p2.y = y1;
	line.color = hex(value);
	line.width = width;
	line.round_start = 1;
	line.round_end = 1;
	lv_draw_line(layer, &line);
}

void drawAxisText(lv_layer_t* layer, int x1, int y1, int x2, lv_text_align_t align,
				  const char* text) {
	lv_draw_label_dsc_t label;
	lv_draw_label_dsc_init(&label);
	label.font = &lv_font_montserrat_10;
	label.color = hex(color::muted);
	label.align = align;
	label.text = text;
	label.text_local = 1;
	lv_area_t area;
	area.x1 = x1;
	area.y1 = y1;
	area.x2 = x2;
	area.y2 = y1 + 12;
	lv_draw_label(layer, &label, &area);
}

void drawChart(lv_event_t* event) {
	if (latest == nullptr) {
		return;
	}
	lv_layer_t* layer = lv_event_get_layer(event);
	lv_area_t bounds;
	lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(event)), &bounds);
	const int left = bounds.x1 + plotLeft;
	const int right = bounds.x1 + plotRight;
	const int top = bounds.y1 + plotTop;
	const int bottom = bounds.y1 + plotBottom;

	const int loop = static_cast<int>(latest->loop);
	const PidRun& current = latest->current[loop];
	const PidRun& previous = latest->previous[loop];

	float duration = 1;
	float low = 0;
	float high = loop == 0 ? 24.0f : 90.0f;
	for (const PidRun* run : {&current, &previous}) {
		if (!run->valid) {
			continue;
		}
		high = std::fmax(high, run->target);
		for (int i = 0; i < run->count; ++i) {
			duration = std::fmax(duration, run->timeS[i]);
			low = std::fmin(low, run->value[i]);
			high = std::fmax(high, run->value[i]);
		}
	}
	const float yStep = niceStep((high - low) * 1.08f, 4);
	low = std::floor(low / yStep) * yStep;
	high = std::ceil(high * 1.04f / yStep) * yStep;
	const float xStep = niceStep(duration, 6);
	duration = std::ceil(duration / xStep - 0.01f) * xStep;

	auto px = [&](float t) {
		return left + static_cast<int>(std::lround(t / duration * (right - left)));
	};
	auto py = [&](float v) {
		return bottom - static_cast<int>(std::lround((v - low) / (high - low) * (bottom - top)));
	};

	char text[16];
	for (float v = low; v <= high + yStep / 2; v += yStep) {
		drawSegment(layer, left, py(v), right, py(v), color::raised, 1);
		std::snprintf(text, sizeof(text), "%g", static_cast<double>(std::round(v * 100) / 100));
		drawAxisText(layer, bounds.x1 + 2, py(v) - 6, left - 6, LV_TEXT_ALIGN_RIGHT, text);
	}
	for (float t = 0; t <= duration + xStep / 2; t += xStep) {
		std::snprintf(text, sizeof(text), "%gs", static_cast<double>(std::round(t * 100) / 100));
		drawSegment(layer, px(t), bottom, px(t), bottom + 2, color::border, 1);
		const int x = px(t);
		const bool last = x > right - 12;
		drawAxisText(layer, last ? x - 28 : x - 16, bottom + 3, last ? x + 4 : x + 16,
					 last ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_CENTER, text);
	}

	auto drawRun = [&](const PidRun& run, std::uint32_t value, int width) {
		for (int i = 1; i < run.count; ++i) {
			drawSegment(layer, px(run.timeS[i - 1]), py(run.value[i - 1]), px(run.timeS[i]),
						py(run.value[i]), value, width);
		}
	};

	const PidRun& reference = current.valid ? current : previous;
	if (reference.valid) {
		const int y = py(reference.target);
		for (int x = left; x < right; x += 10) {
			drawSegment(layer, x, y, x + 5 < right ? x + 5 : right, y, color::amber, 1);
		}
	}
	if (previous.valid) {
		drawRun(previous, color::violet, 1);
	}
	if (current.valid) {
		drawRun(current, color::cyan, 2);
	}
}

void createLegend(lv_obj_t* parent, int x, std::uint32_t swatch, const char* text) {
	makeBox(parent, x, 9, 10, 3, swatch, 1);
	makeLabel(parent, x + 14, 4, &lv_font_montserrat_10, color::muted, text);
}

void onLoopClicked(lv_event_t* event) {
	backend->setTunerLoop(static_cast<Loop>(
		reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(event))));
}

void onTunerClicked(lv_event_t*) {
	backend->toggleTuner();
}
}

void createPidPage(lv_obj_t* page, Backend& source) {
	backend = &source;
	makeLabel(page, 8, 9, &lv_font_montserrat_16, color::text, "PID LAB");
	constexpr const char* loopNames[loopCount] = {"DRIVE", "TURN"};
	for (int i = 0; i < loopCount; ++i) {
		loopButtons[i] = makeButton(page, 96 + i * 66, 5, 62, 28, loopNames[i],
									&lv_font_montserrat_12, onLoopClicked,
									reinterpret_cast<void*>(static_cast<std::uintptr_t>(i)));
	}
	tunerButton = makeButton(page, pageWidth - 138, 5, 130, 28, "START TUNER",
							 &lv_font_montserrat_12, onTunerClicked, nullptr);
	tunerLabel = lv_obj_get_child(tunerButton, 0);

	constexpr const char* gainNames[3] = {"kP", "kI", "kD"};
	constexpr int gainWidth = 112;
	for (int i = 0; i < 3; ++i) {
		gainBoxes[i] = makeBox(page, 8 + i * (gainWidth + 4), 39, gainWidth, 32);
		makeLabel(gainBoxes[i], 10, 9, &lv_font_montserrat_12, color::muted, gainNames[i]);
		gainValues[i] = makeLabel(gainBoxes[i], 0, 0, &lv_font_montserrat_16, color::text, "");
		lv_obj_align(gainValues[i], LV_ALIGN_RIGHT_MID, -10, 0);
	}
	lv_obj_t* stepBox = makeBox(page, 8 + 3 * (gainWidth + 4), 39,
								pageWidth - 16 - 3 * (gainWidth + 4), 32);
	makeLabel(stepBox, 8, 3, &lv_font_montserrat_10, color::muted, "STEP");
	stepValue = makeLabel(stepBox, 8, 15, &lv_font_montserrat_12, color::text, "");

	chart = makeBox(page, chartX, chartY, chartWidth, chartHeight);
	lv_obj_add_event_cb(chart, drawChart, LV_EVENT_DRAW_MAIN_END, nullptr);
	createLegend(chart, plotLeft, color::cyan, "Response");
	createLegend(chart, plotLeft + 80, color::amber, "Target");
	createLegend(chart, plotLeft + 148, color::violet, "Previous run");
	emptyNote = makeLabel(chart, 0, 0, &lv_font_montserrat_12, color::muted, "");
	lv_obj_align(emptyNote, LV_ALIGN_CENTER, 14, 0);

	constexpr const char* metricNames[3] = {"OVERSHOOT", "SETTLE TIME", "FINAL ERROR"};
	constexpr int metricWidth = 84;
	for (int i = 0; i < 3; ++i) {
		lv_obj_t* box = makeBox(page, 8 + i * (metricWidth + 4), 204, metricWidth, 32);
		makeLabel(box, 8, 2, &lv_font_montserrat_10, color::muted, metricNames[i]);
		metricValues[i] = makeLabel(box, 8, 15, &lv_font_montserrat_12, color::text, "--");
	}
	const int messageX = 8 + 3 * (metricWidth + 4) + 4;
	message = makeLabel(page, messageX, 206, &lv_font_montserrat_10, color::muted, "");
	lv_obj_set_width(message, pageWidth - messageX - 8);
	lv_label_set_long_mode(message, LV_LABEL_LONG_WRAP);
}

void updatePidPage(const PidView& view) {
	latest = &view;
	if (shownOnce && view.revision == shownRevision) {
		return;
	}
	shownOnce = true;
	shownRevision = view.revision;

	const int loop = static_cast<int>(view.loop);
	for (int i = 0; i < loopCount; ++i) {
		setHighlighted(loopButtons[i], i == loop);
	}
	const bool on = view.state != TunerState::Off;
	setHighlighted(tunerButton, on, color::green);
	setText(tunerLabel, view.state == TunerState::Running ? LV_SYMBOL_PLAY " TESTING"
						: on ? LV_SYMBOL_POWER " TUNER ON" : "START TUNER");

	char text[48];
	const Gains& gains = view.gains[loop];
	const float values[3] = {gains.kP, gains.kI, gains.kD};
	for (int i = 0; i < 3; ++i) {
		std::snprintf(text, sizeof(text), "%.3f", static_cast<double>(values[i]));
		setText(gainValues[i], text);
		lv_obj_align(gainValues[i], LV_ALIGN_RIGHT_MID, -10, 0);
		const bool selected = on && view.selectedGain == i;
		setHighlighted(gainBoxes[i], selected);
		setTextColor(gainValues[i], selected ? color::cyan : color::text);
	}
	std::snprintf(text, sizeof(text), "%g", static_cast<double>(view.step));
	setText(stepValue, text);

	const PidRun& run = view.current[loop];
	const char* unit = loop == 0 ? "in" : "\xC2\xB0";
	if (run.valid && run.complete) {
		std::snprintf(text, sizeof(text), "%.1f%%", static_cast<double>(run.overshootPercent));
		setText(metricValues[0], text);
		if (run.settleTimeS >= 0) {
			std::snprintf(text, sizeof(text), "%.2f s", static_cast<double>(run.settleTimeS));
		} else {
			std::snprintf(text, sizeof(text), "Not settled");
		}
		setText(metricValues[1], text);
		// Avoid showing "-0.00".
		const float error = std::fabs(run.finalError) < 0.005f ? 0 : run.finalError;
		std::snprintf(text, sizeof(text), "%.2f %s", static_cast<double>(error), unit);
		setText(metricValues[2], text);
	} else {
		for (lv_obj_t* metric : metricValues) {
			setText(metric, "--");
		}
	}
	setText(message, view.message);

	const bool hasData = run.valid || view.previous[loop].valid;
	setText(emptyNote, hasData ? ""
					   : on ? "Press A on the controller to run a test"
							: "Tap START TUNER, then press A to test");
	lv_obj_align(emptyNote, LV_ALIGN_CENTER, 14, 0);
	lv_obj_invalidate(chart);
}
}
