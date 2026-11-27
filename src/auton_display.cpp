#include "main.h"
#include "auton_display.hpp"
#include "auton_path.hpp"
#include "pros/screen.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <atomic>

namespace auton_display {
namespace {
constexpr int fieldLeft = 8;
constexpr int fieldTop = 8;
constexpr int fieldSize = 224;
constexpr int selectorLeft = 248;
constexpr int selectorRight = 471;
constexpr int selectorButtonHeight = 36;
constexpr std::uint32_t imageWidth = 768;
constexpr std::uint32_t imageHeight = 768;
constexpr std::uint32_t imageRowSize = imageWidth * 3;
constexpr char imagePath[] = "/usd/override.bmp";

static_assert(auton_path::nearSide2WaypointCount > 8, "Preview expects autonomous targets through waypoint 8");

constexpr auton_path::NearSide2Waypoint nearSide2Waypoints[] = {
	auton_path::nearSide2Waypoints[0],
	auton_path::nearSide2Waypoints[1],
	auton_path::nearSide2Waypoints[2],
	auton_path::nearSide2Waypoints[3],
	auton_path::nearSide2Waypoints[4],
	auton_path::nearSide2Waypoints[5],
	auton_path::nearSide2Waypoints[6],
	auton_path::nearSide2Waypoints[7],
	auton_path::nearSide2Waypoints[8],
};
constexpr std::size_t nearSide2WaypointCount =
	sizeof(nearSide2Waypoints) / sizeof(nearSide2Waypoints[0]);

constexpr std::uint16_t animationTaskStackDepth = 2048;

struct RoutineOption {
	AutonomousRoutine routine;
	const char* label;
	int top;
};

constexpr RoutineOption routineOptions[] = {
	{AutonomousRoutine::NearSide2, "NEAR SIDE 2", 56},
	{AutonomousRoutine::FarSide2, "FAR SIDE 2", 100},
};
constexpr std::size_t routineOptionCount =
	sizeof(routineOptions) / sizeof(routineOptions[0]);

struct PreviewMoveSettings {
	float maxSpeed;
	bool forwards;
};

// Mirrors the moveToPoint options in main.cpp for the on-screen preview.
constexpr PreviewMoveSettings previewMoveSettings[] = {
	{80, true},
	{70, true},
	{80, false},
	{60, true},
	{70, true},
	{80, false},
	{60, true},
	{70, true},
};
static_assert(
	sizeof(previewMoveSettings) / sizeof(previewMoveSettings[0]) == nearSide2WaypointCount - 1,
	"Every displayed path segment needs movement settings"
);
constexpr bool validPreviewMoveSettings() {
	for (const PreviewMoveSettings& movement : previewMoveSettings) {
		if (movement.maxSpeed <= 0 || movement.maxSpeed > 127) {
			return false;
		}
	}
	return true;
}
static_assert(validPreviewMoveSettings(), "Preview movement speeds must be between 1 and 127");

struct StepNumberOffset {
	int x;
	int y;
};

constexpr StepNumberOffset stepNumberOffsets[] = {
	{2, -16},
	{-11, -15},
	{-14, -19},
	{-12, 11},
	{-4, -19},
	{5, -17},
	{2, -16},
	{-11, 6},
	{8, -5},
};

constexpr std::uint8_t digitRows[9][5] = {
	{7, 5, 5, 5, 7},
	{2, 6, 2, 2, 7},
	{7, 1, 7, 4, 7},
	{7, 1, 7, 1, 7},
	{5, 5, 7, 1, 1},
	{7, 4, 7, 1, 7},
	{7, 4, 7, 5, 7},
	{7, 1, 1, 1, 1},
	{7, 5, 7, 5, 7},
};

static_assert(
	sizeof(stepNumberOffsets) / sizeof(stepNumberOffsets[0]) == nearSide2WaypointCount,
	"Every displayed waypoint needs a number-label position"
);

std::uint8_t imageRow[imageRowSize];
std::uint32_t screenRow[fieldSize];

struct BitmapInfo {
	std::uint32_t pixelOffset;
	std::uint32_t rowStride;
	bool topDown;
};

pros::Mutex animationLifecycleMutex;
pros::Mutex routineSelectionMutex;
pros::task_t animationTask = nullptr;
std::atomic<bool> animationStopRequested{false};
std::atomic<bool> animationTaskReadyToDelete{false};
AutonomousRoutine selectedRoutine = AutonomousRoutine::NearSide2;
bool autonomousActive = false;

struct ScreenPoint {
	int x;
	int y;
};

struct RobotMarker {
	ScreenPoint center;
	ScreenPoint corners[4];
	ScreenPoint front;
	int left;
	int top;
	int right;
	int bottom;
};

std::uint16_t readLittleEndian16(const std::uint8_t* bytes) {
	return static_cast<std::uint16_t>(bytes[0]) |
		   static_cast<std::uint16_t>(bytes[1] << 8);
}

std::uint32_t readLittleEndian32(const std::uint8_t* bytes) {
	return static_cast<std::uint32_t>(bytes[0]) |
		   (static_cast<std::uint32_t>(bytes[1]) << 8) |
		   (static_cast<std::uint32_t>(bytes[2]) << 16) |
		   (static_cast<std::uint32_t>(bytes[3]) << 24);
}

int16_t fieldScreenX(double x) {
	return static_cast<int16_t>(fieldLeft + (x + 72.0) * fieldSize / 144.0);
}

int16_t fieldScreenY(double y) {
	return static_cast<int16_t>(fieldTop + (72.0 - y) * fieldSize / 144.0);
}

bool overlaps(int leftA, int topA, int rightA, int bottomA, int leftB, int topB, int rightB, int bottomB) {
	return leftA <= rightB && rightA >= leftB && topA <= bottomB && bottomA >= topB;
}

bool circleIntersectsRegion(
	int x,
	int y,
	int radius,
	int left,
	int top,
	int right,
	int bottom
) {
	return overlaps(x - radius, y - radius, x + radius, y + radius, left, top, right, bottom);
}

void drawDottedPath(int clipLeft, int clipTop, int clipRight, int clipBottom) {
	using namespace pros;
	using namespace pros::screen;

	for (std::size_t i = 1; i < nearSide2WaypointCount; ++i) {
		const int x0 = fieldScreenX(nearSide2Waypoints[i - 1].x);
		const int y0 = fieldScreenY(nearSide2Waypoints[i - 1].y);
		const int x1 = fieldScreenX(nearSide2Waypoints[i].x);
		const int y1 = fieldScreenY(nearSide2Waypoints[i].y);
		const int dx = x1 - x0;
		const int dy = y1 - y0;
		const int distanceX = dx < 0 ? -dx : dx;
		const int distanceY = dy < 0 ? -dy : dy;
		const int steps = distanceX > distanceY ? distanceX : distanceY;

		if (steps == 0) {
			continue;
		}

		set_pen(i == 1 ? Color::orange : Color::lime);
		for (int step = 0; step < steps; step += 4) {
			const int x = x0 + dx * step / steps;
			const int y = y0 + dy * step / steps;
			if (circleIntersectsRegion(x, y, 1, clipLeft, clipTop, clipRight, clipBottom)) {
				fill_circle(x, y, 1);
			}
		}
		if (circleIntersectsRegion(x1, y1, 1, clipLeft, clipTop, clipRight, clipBottom)) {
			fill_circle(x1, y1, 1);
		}
	}
}

RobotMarker robotMarkerAt(int x, int y, int directionX, int directionY) {
	const double directionLength = std::sqrt(
		static_cast<double>(directionX) * directionX +
		static_cast<double>(directionY) * directionY
	);
	constexpr double halfLength = 5.0;
	constexpr double halfWidth = 4.0;
	const double forwardX = directionLength == 0 ? 0 : directionX / directionLength;
	const double forwardY = directionLength == 0 ? -1 : directionY / directionLength;
	const double sideX = -forwardY;
	const double sideY = forwardX;
	RobotMarker marker{};
	marker.center = {x, y};
	marker.corners[0] = {
		static_cast<int>(std::lround(x + forwardX * halfLength - sideX * halfWidth)),
		static_cast<int>(std::lround(y + forwardY * halfLength - sideY * halfWidth))
	};
	marker.corners[1] = {
		static_cast<int>(std::lround(x + forwardX * halfLength + sideX * halfWidth)),
		static_cast<int>(std::lround(y + forwardY * halfLength + sideY * halfWidth))
	};
	marker.corners[2] = {
		static_cast<int>(std::lround(x - forwardX * halfLength + sideX * halfWidth)),
		static_cast<int>(std::lround(y - forwardY * halfLength + sideY * halfWidth))
	};
	marker.corners[3] = {
		static_cast<int>(std::lround(x - forwardX * halfLength - sideX * halfWidth)),
		static_cast<int>(std::lround(y - forwardY * halfLength - sideY * halfWidth))
	};
	marker.front = {
		static_cast<int>(std::lround(x + forwardX * halfLength)),
		static_cast<int>(std::lround(y + forwardY * halfLength))
	};
	marker.left = marker.right = marker.corners[0].x;
	marker.top = marker.bottom = marker.corners[0].y;
	for (const ScreenPoint& corner : marker.corners) {
		if (corner.x < marker.left) {
			marker.left = corner.x;
		}
		if (corner.x > marker.right) {
			marker.right = corner.x;
		}
		if (corner.y < marker.top) {
			marker.top = corner.y;
		}
		if (corner.y > marker.bottom) {
			marker.bottom = corner.y;
		}
	}
	return marker;
}

void drawRobotMarker(const RobotMarker& marker) {
	using namespace pros;
	using namespace pros::screen;

	set_pen(Color::dark_gray);
	for (int scanY = marker.top; scanY <= marker.bottom; ++scanY) {
		int intersections[4];
		int intersectionCount = 0;
		for (int edge = 0; edge < 4; ++edge) {
			const ScreenPoint& first = marker.corners[edge];
			const ScreenPoint& second = marker.corners[(edge + 1) % 4];
			if ((first.y <= scanY && second.y > scanY) ||
				(second.y <= scanY && first.y > scanY)) {
				intersections[intersectionCount++] =
					first.x + (scanY - first.y) * (second.x - first.x) /
						(second.y - first.y);
			}
		}
		if (intersectionCount == 2) {
			const int left = intersections[0] < intersections[1]
				? intersections[0]
				: intersections[1];
			const int right = intersections[0] > intersections[1]
				? intersections[0]
				: intersections[1];
			draw_line(left, scanY, right, scanY);
		}
	}

	set_pen(Color::white);
	for (int edge = 0; edge < 4; ++edge) {
		const ScreenPoint& first = marker.corners[edge];
		const ScreenPoint& second = marker.corners[(edge + 1) % 4];
		draw_line(first.x, first.y, second.x, second.y);
	}
	draw_line(
		marker.center.x,
		marker.center.y,
		marker.front.x,
		marker.front.y
	);
}

void drawGoalMarker(int x, int y) {
	using namespace pros;
	using namespace pros::screen;

	set_pen(Color::white);
	draw_line(x, y - 2, x, y - 12);
	fill_rect(x + 1, y - 12, x + 6, y - 7);
	set_pen(Color::black);
	fill_rect(x + 3, y - 12, x + 4, y - 10);
	fill_rect(x + 5, y - 9, x + 6, y - 7);
	set_pen(Color::orange);
	fill_circle(x, y, 2);
}

void drawStepNumber(std::size_t step, int x, int y) {
	using namespace pros;
	using namespace pros::screen;

	const int left = x + stepNumberOffsets[step].x;
	const int top = y + stepNumberOffsets[step].y;
	constexpr int digitScale = 2;
	set_pen(Color::black);
	fill_rect(left, top, left + 9, top + 13);
	set_pen(Color::orange);
	draw_rect(left, top, left + 9, top + 13);
	for (int row = 0; row < 5; ++row) {
		for (int column = 0; column < 3; ++column) {
			if (digitRows[step][row] & (1 << (2 - column))) {
				const int pixelLeft = left + 2 + column * digitScale;
				const int pixelTop = top + 2 + row * digitScale;
				set_pen(Color::white);
				fill_rect(
					pixelLeft,
					pixelTop,
					pixelLeft + digitScale - 1,
					pixelTop + digitScale - 1
				);
			}
		}
	}
}

void redrawStaticOverlays(int left, int top, int right, int bottom) {
	using namespace pros;
	using namespace pros::screen;

	drawDottedPath(left, top, right, bottom);
	set_pen(Color::white);
	for (std::size_t i = 1; i + 1 < nearSide2WaypointCount; ++i) {
		const int x = fieldScreenX(nearSide2Waypoints[i].x);
		const int y = fieldScreenY(nearSide2Waypoints[i].y);
		if (circleIntersectsRegion(x, y, 2, left, top, right, bottom)) {
			fill_circle(x, y, 2);
		}
	}

	const int goalX = fieldScreenX(nearSide2Waypoints[nearSide2WaypointCount - 1].x);
	const int goalY = fieldScreenY(nearSide2Waypoints[nearSide2WaypointCount - 1].y);
	if (overlaps(goalX - 2, goalY - 12, goalX + 6, goalY + 2, left, top, right, bottom)) {
		drawGoalMarker(goalX, goalY);
	}

	for (std::size_t i = 0; i < nearSide2WaypointCount; ++i) {
		const int labelLeft = fieldScreenX(nearSide2Waypoints[i].x) + stepNumberOffsets[i].x;
		const int labelTop = fieldScreenY(nearSide2Waypoints[i].y) + stepNumberOffsets[i].y;
		if (overlaps(labelLeft, labelTop, labelLeft + 9, labelTop + 13, left, top, right, bottom)) {
			drawStepNumber(
				i,
				fieldScreenX(nearSide2Waypoints[i].x),
				fieldScreenY(nearSide2Waypoints[i].y)
			);
		}
	}
}

bool restoreRobotMarker(
	const RobotMarker& marker,
	FILE* image,
	const BitmapInfo& bitmap
) {
	const int left = marker.left < fieldLeft ? fieldLeft : marker.left;
	const int top = marker.top < fieldTop ? fieldTop : marker.top;
	const int fieldRight = fieldLeft + fieldSize - 1;
	const int fieldBottom = fieldTop + fieldSize - 1;
	const int right = marker.right > fieldRight ? fieldRight : marker.right;
	const int bottom = marker.bottom > fieldBottom ? fieldBottom : marker.bottom;
	if (left > right || top > bottom) {
		return true;
	}

	const int imageX = left - fieldLeft;
	const int imageY = top - fieldTop;
	const int patchWidth = right - left + 1;
	const std::uint32_t sourceStartX =
		static_cast<std::uint32_t>(imageX) * (imageWidth - 1) / (fieldSize - 1);
	const std::uint32_t sourceEndX =
		static_cast<std::uint32_t>(imageX + patchWidth - 1) *
		(imageWidth - 1) / (fieldSize - 1);
	const std::size_t sourceBytes = (sourceEndX - sourceStartX + 1) * 3;

	for (int y = top; y <= bottom; ++y) {
		const int rowImageY = y - fieldTop;
		const std::uint32_t sourceY =
			static_cast<std::uint32_t>(rowImageY) * (imageHeight - 1) / (fieldSize - 1);
		const std::uint32_t fileY =
			bitmap.topDown ? sourceY : imageHeight - 1 - sourceY;
		const long rowOffset = static_cast<long>(
			bitmap.pixelOffset + fileY * bitmap.rowStride + sourceStartX * 3
		);
		if (std::fseek(image, rowOffset, SEEK_SET) != 0 ||
			std::fread(imageRow, 1, sourceBytes, image) != sourceBytes) {
			return false;
		}

		for (int x = 0; x < patchWidth; ++x) {
			const std::uint32_t sourceX =
				static_cast<std::uint32_t>(imageX + x) * (imageWidth - 1) / (fieldSize - 1);
			const std::uint32_t pixelOffsetInRow = (sourceX - sourceStartX) * 3;
			const std::uint32_t blue = imageRow[pixelOffsetInRow];
			const std::uint32_t green = imageRow[pixelOffsetInRow + 1];
			const std::uint32_t red = imageRow[pixelOffsetInRow + 2];
			screenRow[x] = (red << 16) | (green << 8) | blue;
		}

		if (pros::screen::copy_area(
				left,
				static_cast<std::int16_t>(y),
				right,
				static_cast<std::int16_t>(y),
				screenRow,
				patchWidth
			) == static_cast<std::uint32_t>(PROS_ERR)) {
			return false;
		}
	}
	redrawStaticOverlays(left, top, right, bottom);
	return true;
}

const char* readBitmapInfo(FILE* image, BitmapInfo& bitmap) {
	std::uint8_t header[54];
	if (std::fseek(image, 0, SEEK_SET) != 0 ||
		std::fread(header, 1, sizeof(header), image) != sizeof(header)) {
		return "BMP HEADER ERROR";
	}

	const std::uint32_t dibHeaderSize = readLittleEndian32(header + 14);
	const std::uint32_t bmpWidth = readLittleEndian32(header + 18);
	const std::int32_t bmpHeight =
		static_cast<std::int32_t>(readLittleEndian32(header + 22));
	const bool topDown = bmpHeight == -static_cast<std::int32_t>(imageHeight);
	const bool validHeight =
		bmpHeight == static_cast<std::int32_t>(imageHeight) || topDown;
	const std::uint16_t colorPlanes = readLittleEndian16(header + 26);
	const std::uint16_t bitsPerPixel = readLittleEndian16(header + 28);
	const std::uint32_t compression = readLittleEndian32(header + 30);
	const std::uint32_t pixelOffset = readLittleEndian32(header + 10);

	if (header[0] != 'B' || header[1] != 'M' || dibHeaderSize < 40 ||
		pixelOffset < sizeof(header) || bmpWidth != imageWidth || !validHeight ||
		colorPlanes != 1 || bitsPerPixel != 24 || compression != 0) {
		return "USE 768x768 RGB BMP";
	}

	bitmap.pixelOffset = pixelOffset;
	bitmap.rowStride = (imageWidth * 3 + 3) & ~3U;
	bitmap.topDown = topDown;
	return nullptr;
}

const char* drawFieldImage() {
	using namespace pros::screen;

	FILE* image = std::fopen(imagePath, "rb");
	if (image == nullptr) {
		return "SD IMAGE MISSING";
	}

	BitmapInfo bitmap{};
	const char* error = readBitmapInfo(image, bitmap);
	if (error == nullptr) {
		for (int y = 0; y < fieldSize; ++y) {
			const std::uint32_t sourceY =
				static_cast<std::uint32_t>(y) * (imageHeight - 1) / (fieldSize - 1);
			const std::uint32_t fileY =
				bitmap.topDown ? sourceY : imageHeight - 1 - sourceY;
			const long rowOffset = static_cast<long>(
				bitmap.pixelOffset + fileY * bitmap.rowStride
			);
			if (std::fseek(image, rowOffset, SEEK_SET) != 0 ||
				std::fread(imageRow, 1, bitmap.rowStride, image) != bitmap.rowStride) {
				error = "SD IMAGE READ ERROR";
				break;
			}

			for (int x = 0; x < fieldSize; ++x) {
				const std::uint32_t sourceX =
					static_cast<std::uint32_t>(x) * (imageWidth - 1) / (fieldSize - 1);
				const std::uint32_t pixelOffsetInRow = sourceX * 3;
				const std::uint32_t blue = imageRow[pixelOffsetInRow];
				const std::uint32_t green = imageRow[pixelOffsetInRow + 1];
				const std::uint32_t red = imageRow[pixelOffsetInRow + 2];
				screenRow[x] = (red << 16) | (green << 8) | blue;
			}

			const std::int16_t screenY = static_cast<std::int16_t>(fieldTop + y);
			if (copy_area(
					fieldLeft,
					screenY,
					fieldLeft + fieldSize - 1,
					screenY,
					screenRow,
					fieldSize
				) == static_cast<std::uint32_t>(PROS_ERR)) {
				error = "SCREEN DRAW ERROR";
				break;
			}
		}
	}

	if (std::fclose(image) != 0 && error == nullptr) {
		error = "SD IMAGE CLOSE ERROR";
	}
	if (error != nullptr) {
		set_pen(pros::Color::black);
		fill_rect(fieldLeft, fieldTop, fieldLeft + fieldSize, fieldTop + fieldSize);
	}
	return error;
}

const char* routineLabel(AutonomousRoutine routine) {
	for (const RoutineOption& option : routineOptions) {
		if (option.routine == routine) {
			return option.label;
		}
	}
	return "UNKNOWN";
}

void drawAutonomousSelector() {
	using namespace pros;
	using namespace pros::screen;

	routineSelectionMutex.take();
	const AutonomousRoutine currentRoutine = selectedRoutine;
	routineSelectionMutex.give();

	set_pen(Color::dark_gray);
	draw_line(238, 0, 238, 239);
	set_pen(Color::white);
	print(TEXT_MEDIUM, selectorLeft, 12, "AUTON SELECTOR");
	print(
		TEXT_MEDIUM,
		selectorLeft,
		34,
		"AVAILABLE ROUTINES: %d",
		static_cast<int>(routineOptionCount)
	);

	for (const RoutineOption& option : routineOptions) {
		const bool isSelected = option.routine == currentRoutine;
		const int buttonBottom = option.top + selectorButtonHeight;
		set_pen(isSelected ? Color::forest_green : Color::dark_slate_gray);
		fill_rect(selectorLeft, option.top, selectorRight, buttonBottom);
		set_pen(isSelected ? Color::lime : Color::light_gray);
		draw_rect(selectorLeft, option.top, selectorRight, buttonBottom);
		set_pen(Color::white);
		print(TEXT_MEDIUM, selectorLeft + 12, option.top + 10, "%s", option.label);
	}

	print(TEXT_MEDIUM, selectorLeft, 150, "SELECTED: %s", routineLabel(currentRoutine));
	set_pen(Color::light_gray);
	print(TEXT_MEDIUM, selectorLeft, 176, "Tap a routine to select");
	print(TEXT_MEDIUM, selectorLeft, 198, "Selection locks in auton");
}

void drawPreviewFrame() {
	using namespace pros;
	using namespace pros::screen;

	set_pen(Color::black);
	fill_rect(0, 0, 479, 239);

	const char* imageError = drawFieldImage();
	if (imageError != nullptr) {
		set_pen(Color::red);
		print(TEXT_MEDIUM, 14, 108, "%s", imageError);
		set_pen(Color::white);
		print(TEXT_MEDIUM, 14, 126, "COPY BMP TO SD ROOT");
	}
	set_pen(Color::light_gray);
	draw_rect(fieldLeft, fieldTop, fieldLeft + fieldSize, fieldTop + fieldSize);

	drawDottedPath(fieldLeft, fieldTop, fieldLeft + fieldSize - 1, fieldTop + fieldSize - 1);

	set_pen(Color::white);
	for (std::size_t i = 1; i + 1 < nearSide2WaypointCount; ++i) {
		fill_circle(
			fieldScreenX(nearSide2Waypoints[i].x),
			fieldScreenY(nearSide2Waypoints[i].y),
			2
		);
	}
	drawGoalMarker(
		fieldScreenX(nearSide2Waypoints[nearSide2WaypointCount - 1].x),
		fieldScreenY(nearSide2Waypoints[nearSide2WaypointCount - 1].y)
	);
	for (std::size_t i = 0; i < nearSide2WaypointCount; ++i) {
		drawStepNumber(
			i,
			fieldScreenX(nearSide2Waypoints[i].x),
			fieldScreenY(nearSide2Waypoints[i].y)
		);
	}

	drawAutonomousSelector();
}

void serviceAutonomousSelectorTouch() {
	static std::int32_t lastPressCount = -1;
	const pros::screen_touch_status_s_t touch = pros::screen::touch_status();
	if (touch.touch_status == pros::E_TOUCH_ERROR || touch.press_count < 0) {
		return;
	}
	if (lastPressCount < 0) {
		lastPressCount = touch.press_count;
		return;
	}
	if (touch.press_count == lastPressCount) {
		return;
	}
	lastPressCount = touch.press_count;

	if (touch.x < selectorLeft || touch.x > selectorRight) {
		return;
	}

	const RoutineOption* tappedOption = nullptr;
	for (const RoutineOption& option : routineOptions) {
		if (touch.y >= option.top &&
			touch.y <= option.top + selectorButtonHeight) {
			tappedOption = &option;
			break;
		}
	}
	if (tappedOption == nullptr) {
		return;
	}

	routineSelectionMutex.take();
	const bool selectionChanged =
		!autonomousActive && selectedRoutine != tappedOption->routine;
	if (selectionChanged) {
		selectedRoutine = tappedOption->routine;
	}
	routineSelectionMutex.give();
	if (selectionChanged) {
		drawAutonomousSelector();
	}
}

void waitForTaskDeletion() {
	while (!animationStopRequested.load(std::memory_order_acquire)) {
		serviceAutonomousSelectorTouch();
		pros::delay(20);
	}
	animationTaskReadyToDelete.store(true, std::memory_order_release);
	while (true) {
		pros::c::task_notify_take(true, TIMEOUT_MAX);
	}
}

bool delayUnlessStopping(std::uint32_t milliseconds) {
	constexpr std::uint32_t delaySliceMs = 20;
	while (milliseconds > 0 && !animationStopRequested.load(std::memory_order_acquire)) {
		serviceAutonomousSelectorTouch();
		const std::uint32_t delayMs =
			milliseconds < delaySliceMs ? milliseconds : delaySliceMs;
		pros::delay(delayMs);
		milliseconds -= delayMs;
	}
	return !animationStopRequested.load(std::memory_order_acquire);
}

void animatePath(void*) {
	using namespace pros;
	using namespace pros::screen;

	FILE* image = std::fopen(imagePath, "rb");
	if (image == nullptr) {
		set_pen(Color::red);
		print(TEXT_MEDIUM, 240, 222, "SD IMAGE MISSING");
		waitForTaskDeletion();
		return;
	}
	BitmapInfo bitmap{};
	const char* imageError = readBitmapInfo(image, bitmap);
	if (imageError != nullptr) {
		set_pen(Color::red);
		print(TEXT_MEDIUM, 240, 222, "%s", imageError);
		std::fclose(image);
		waitForTaskDeletion();
		return;
	}

	while (!animationStopRequested.load(std::memory_order_acquire)) {
		int previousX = fieldScreenX(nearSide2Waypoints[0].x);
		int previousY = fieldScreenY(nearSide2Waypoints[0].y);
		const PreviewMoveSettings& firstMove = previewMoveSettings[0];
		const int firstDirection = firstMove.forwards ? 1 : -1;
		RobotMarker previousMarker = robotMarkerAt(
			previousX,
			previousY,
			(fieldScreenX(nearSide2Waypoints[1].x) - previousX) * firstDirection,
			(fieldScreenY(nearSide2Waypoints[1].y) - previousY) * firstDirection
		);
		drawRobotMarker(previousMarker);

		bool markerVisible = true;
		bool restoreFailed = false;
		for (std::size_t i = 1; i < nearSide2WaypointCount; ++i) {
			if (animationStopRequested.load(std::memory_order_acquire)) {
				break;
			}
			const PreviewMoveSettings& movement = previewMoveSettings[i - 1];
			const int targetX = fieldScreenX(nearSide2Waypoints[i].x);
			const int targetY = fieldScreenY(nearSide2Waypoints[i].y);
			const int startX = previousX;
			const int startY = previousY;
			const int dx = targetX - startX;
			const int dy = targetY - startY;
			const int distanceX = dx < 0 ? -dx : dx;
			const int distanceY = dy < 0 ? -dy : dy;
			const int distance = distanceX > distanceY ? distanceX : distanceY;
			const int samples = (distance + 3) / 4;
			const int direction = movement.forwards ? 1 : -1;
			const std::uint32_t frameDelayMs = static_cast<std::uint32_t>(
				35.0f * 127.0f / movement.maxSpeed + 0.5f
			);

			if (samples == 0) {
				continue;
			}

			for (int sample = 1;
				 sample <= samples && !animationStopRequested.load(std::memory_order_acquire);
				 ++sample) {
				const int x = startX + dx * sample / samples;
				const int y = startY + dy * sample / samples;
				if (!restoreRobotMarker(previousMarker, image, bitmap)) {
					set_pen(Color::red);
					print(TEXT_MEDIUM, 240, 222, "ROBOT RESTORE ERROR");
					restoreFailed = true;
					break;
				}
				markerVisible = false;
				if (animationStopRequested.load(std::memory_order_acquire)) {
					break;
				}
				previousMarker = robotMarkerAt(x, y, dx * direction, dy * direction);
				drawRobotMarker(previousMarker);
				markerVisible = true;
				previousX = x;
				previousY = y;
				if (!delayUnlessStopping(frameDelayMs)) {
					break;
				}
			}
			if (restoreFailed || animationStopRequested.load(std::memory_order_acquire)) {
				break;
			}
		}

		if (markerVisible && !restoreRobotMarker(previousMarker, image, bitmap)) {
			set_pen(Color::red);
			print(TEXT_MEDIUM, 240, 222, "ROBOT RESTORE ERROR");
			restoreFailed = true;
		}
		if (restoreFailed || !delayUnlessStopping(1000)) {
			break;
		}
	}

	if (std::fclose(image) != 0) {
		set_pen(Color::red);
		print(TEXT_MEDIUM, 240, 222, "SD IMAGE CLOSE ERROR");
	}
	waitForTaskDeletion();
}
}

void drawPreview() {
	routineSelectionMutex.take();
	autonomousActive = false;
	routineSelectionMutex.give();

	animationLifecycleMutex.take();
	if (animationTask == nullptr) {
		drawPreviewFrame();
		animationStopRequested.store(false, std::memory_order_release);
		animationTaskReadyToDelete.store(false, std::memory_order_release);
		animationTask = pros::c::task_create(
			animatePath,
			nullptr,
			TASK_PRIORITY_DEFAULT,
			animationTaskStackDepth,
			"Auton Path Animation"
		);
		if (animationTask == nullptr) {
			pros::screen::set_pen(pros::Color::red);
			pros::screen::print(TEXT_MEDIUM, 240, 222, "ANIMATION TASK ERROR");
		}
	}
	animationLifecycleMutex.give();
}

AutonomousRoutine beginAutonomous() {
	routineSelectionMutex.take();
	autonomousActive = true;
	const AutonomousRoutine routine = selectedRoutine;
	routineSelectionMutex.give();
	stopPreview();
	return routine;
}

void stopPreview() {
	animationLifecycleMutex.take();
	if (animationTask != nullptr) {
		animationStopRequested.store(true, std::memory_order_release);
		while (!animationTaskReadyToDelete.load(std::memory_order_acquire)) {
			pros::delay(5);
		}
		pros::c::task_delete(animationTask);
		animationTask = nullptr;
	}
	animationLifecycleMutex.give();
}
}
