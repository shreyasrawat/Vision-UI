#include "main.h"
#include "auton_display.hpp"
#include "auton_path.hpp"
#include "pros/screen.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace auton_display {
namespace {
constexpr int fieldLeft = 8;
constexpr int fieldTop = 8;
constexpr int fieldSize = 224;
constexpr std::uint32_t imageWidth = 768;
constexpr std::uint32_t imageHeight = 768;
constexpr std::uint32_t imageRowSize = imageWidth * 3;
constexpr char imagePath[] = "/usd/override.bmp";

static_assert(auton_path::waypointCount > 8, "Preview expects autonomous targets through waypoint 8");

constexpr auton_path::Waypoint previewWaypoints[] = {
	auton_path::waypoints[0],
	auton_path::waypoints[1],
	auton_path::waypoints[2],
	auton_path::waypoints[3],
	auton_path::waypoints[4],
	auton_path::waypoints[5],
	auton_path::waypoints[6],
	auton_path::waypoints[7],
	auton_path::waypoints[8],
};
constexpr std::size_t previewWaypointCount =
	sizeof(previewWaypoints) / sizeof(previewWaypoints[0]);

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
	sizeof(stepNumberOffsets) / sizeof(stepNumberOffsets[0]) == previewWaypointCount,
	"Every displayed waypoint needs a number-label position"
);

std::uint8_t imageRow[imageRowSize];
std::uint32_t screenRow[fieldSize];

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

void drawDottedPath() {
	using namespace pros;
	using namespace pros::screen;

	for (std::size_t i = 1; i < previewWaypointCount; ++i) {
		const int x0 = fieldScreenX(previewWaypoints[i - 1].x);
		const int y0 = fieldScreenY(previewWaypoints[i - 1].y);
		const int x1 = fieldScreenX(previewWaypoints[i].x);
		const int y1 = fieldScreenY(previewWaypoints[i].y);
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
			fill_circle(x0 + dx * step / steps, y0 + dy * step / steps, 1);
		}
		fill_circle(x1, y1, 1);
	}
}

void drawRobotMarker(int x, int y) {
	using namespace pros;
	using namespace pros::screen;

	set_pen(Color::dark_gray);
	fill_rect(x - 5, y - 4, x + 5, y + 4);
	set_pen(Color::white);
	draw_rect(x - 5, y - 4, x + 5, y + 4);
	draw_line(x, y - 4, x, y - 9);
	draw_line(x, y - 9, x - 2, y - 6);
	draw_line(x, y - 9, x + 2, y - 6);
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

const char* drawFieldImage() {
	using namespace pros::screen;

	FILE* image = std::fopen(imagePath, "rb");
	if (image == nullptr) {
		return "SD IMAGE MISSING";
	}

	const char* error = nullptr;
	std::uint8_t header[54];
	if (std::fread(header, 1, sizeof(header), image) != sizeof(header)) {
		error = "BMP HEADER ERROR";
	} else {
		const std::uint32_t pixelOffset = readLittleEndian32(header + 10);
		const std::uint32_t dibHeaderSize = readLittleEndian32(header + 14);
		const std::uint32_t bmpWidth = readLittleEndian32(header + 18);
		const std::int32_t bmpHeight = static_cast<std::int32_t>(readLittleEndian32(header + 22));
		const bool topDown = bmpHeight == -static_cast<std::int32_t>(imageHeight);
		const bool validHeight = bmpHeight == static_cast<std::int32_t>(imageHeight) || topDown;
		const std::uint16_t colorPlanes = readLittleEndian16(header + 26);
		const std::uint16_t bitsPerPixel = readLittleEndian16(header + 28);
		const std::uint32_t compression = readLittleEndian32(header + 30);

		if (header[0] != 'B' || header[1] != 'M' || dibHeaderSize < 40 ||
			pixelOffset < sizeof(header) || bmpWidth != imageWidth || !validHeight ||
			colorPlanes != 1 || bitsPerPixel != 24 || compression != 0) {
			error = "USE 768x768 RGB BMP";
		} else {
			const std::uint32_t rowStride = (imageWidth * 3 + 3) & ~3U;
			for (int y = 0; y < fieldSize; ++y) {
				const std::uint32_t sourceY =
					static_cast<std::uint32_t>(y) * (imageHeight - 1) / (fieldSize - 1);
				const std::uint32_t fileY = topDown ? sourceY : imageHeight - 1 - sourceY;
				const long rowOffset = static_cast<long>(pixelOffset + fileY * rowStride);
				if (std::fseek(image, rowOffset, SEEK_SET) != 0 ||
					std::fread(imageRow, 1, rowStride, image) != rowStride) {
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
}

void drawPreview() {
	using namespace pros;
	using namespace pros::screen;

	set_pen(Color::black);
	fill_rect(0, 0, 479, 239);

	set_pen(Color::white);
	print(TEXT_MEDIUM, 240, 6, "AUTON PATH PREVIEW");
	print(TEXT_MEDIUM, 240, 24, "VEX OVERRIDE");
	print(TEXT_MEDIUM, 240, 42, "768x768 SD image");

	const char* imageError = drawFieldImage();
	if (imageError != nullptr) {
		set_pen(Color::red);
		print(TEXT_MEDIUM, 14, 108, "%s", imageError);
		set_pen(Color::white);
		print(TEXT_MEDIUM, 14, 126, "COPY BMP TO SD ROOT");
	}
	set_pen(Color::light_gray);
	draw_rect(fieldLeft, fieldTop, fieldLeft + fieldSize, fieldTop + fieldSize);

	drawDottedPath();

	set_pen(Color::white);
	for (std::size_t i = 1; i + 1 < previewWaypointCount; ++i) {
		fill_circle(
			fieldScreenX(previewWaypoints[i].x),
			fieldScreenY(previewWaypoints[i].y),
			2
		);
	}
	drawRobotMarker(
		fieldScreenX(previewWaypoints[0].x),
		fieldScreenY(previewWaypoints[0].y)
	);
	drawGoalMarker(
		fieldScreenX(previewWaypoints[previewWaypointCount - 1].x),
		fieldScreenY(previewWaypoints[previewWaypointCount - 1].y)
	);
	for (std::size_t i = 0; i < previewWaypointCount; ++i) {
		drawStepNumber(
			i,
			fieldScreenX(previewWaypoints[i].x),
			fieldScreenY(previewWaypoints[i].y)
		);
	}

	set_pen(Color::white);
	print(TEXT_MEDIUM, 240, 66, "Path: orange / green");
	print(TEXT_MEDIUM, 240, 84, "Robot: white");
	print(TEXT_MEDIUM, 240, 102, "Goal: checkered");
	print(TEXT_MEDIUM, 240, 126, "Moves (in):");
	print(
		TEXT_MEDIUM,
		240,
		144,
		"0:(%d,%d) 1:(%d,%d)",
		static_cast<int>(previewWaypoints[0].x),
		static_cast<int>(previewWaypoints[0].y),
		static_cast<int>(previewWaypoints[1].x),
		static_cast<int>(previewWaypoints[1].y)
	);
	print(
		TEXT_MEDIUM,
		240,
		162,
		"2:(%d,%d) 3:(%d,%d)",
		static_cast<int>(previewWaypoints[2].x),
		static_cast<int>(previewWaypoints[2].y),
		static_cast<int>(previewWaypoints[3].x),
		static_cast<int>(previewWaypoints[3].y)
	);
	print(
		TEXT_MEDIUM,
		240,
		180,
		"4:(%d,%d) 5:(%d,%d)",
		static_cast<int>(previewWaypoints[4].x),
		static_cast<int>(previewWaypoints[4].y),
		static_cast<int>(previewWaypoints[5].x),
		static_cast<int>(previewWaypoints[5].y)
	);
	print(
		TEXT_MEDIUM,
		240,
		198,
		"6:(%d,%d) 7:(%d,%d)",
		static_cast<int>(previewWaypoints[6].x),
		static_cast<int>(previewWaypoints[6].y),
		static_cast<int>(previewWaypoints[7].x),
		static_cast<int>(previewWaypoints[7].y)
	);
	print(
		TEXT_MEDIUM,
		240,
		216,
		"8:(%d,%d)",
		static_cast<int>(previewWaypoints[8].x),
		static_cast<int>(previewWaypoints[8].y)
	);
}
}
