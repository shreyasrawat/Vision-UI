#include "common.hpp"
#include "path_preview.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ui {
namespace {
constexpr int fieldX = 8;
constexpr int fieldY = 8;
constexpr int fieldSize = 224;
constexpr int panelX = 240;
constexpr int panelWidth = pageWidth - panelX - 8;
constexpr float pi = 3.14159265f;
constexpr float robotRadius = 15; // covers the drawn robot and its turn ring

// ----------------------------------------------------------------- field image
std::uint32_t fieldPixels[fieldSize * fieldSize];
bool haveImage = false;
lv_image_dsc_t fieldImage;

std::uint32_t read32(const std::uint8_t* bytes) {
	return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8) |
		   (static_cast<std::uint32_t>(bytes[2]) << 16) |
		   (static_cast<std::uint32_t>(bytes[3]) << 24);
}

// Loads a square 24-bit BMP and shrinks it into fieldPixels.
bool loadFieldImage(const char* path) {
	static std::uint8_t row[1024 * 3 + 4];
	std::FILE* file = std::fopen(path, "rb");
	if (file == nullptr) {
		return false;
	}
	std::uint8_t header[54];
	bool ok = std::fread(header, 1, sizeof(header), file) == sizeof(header) &&
			  header[0] == 'B' && header[1] == 'M';
	std::int32_t width = 0;
	std::int32_t height = 0;
	if (ok) {
		width = static_cast<std::int32_t>(read32(header + 18));
		height = static_cast<std::int32_t>(read32(header + 22));
		ok = header[28] == 24 && header[29] == 0 && read32(header + 30) == 0 &&
			 width >= fieldSize && width <= 1024 && (height == width || height == -width);
	}
	if (ok) {
		const std::uint32_t pixelOffset = read32(header + 10);
		const std::uint32_t stride = (static_cast<std::uint32_t>(width) * 3 + 3) & ~3U;
		for (int y = 0; ok && y < fieldSize; ++y) {
			const int sourceY = (2 * y + 1) * width / (2 * fieldSize);
			const int fileY = height < 0 ? sourceY : width - 1 - sourceY;
			ok = std::fseek(file, static_cast<long>(pixelOffset + fileY * stride), SEEK_SET) == 0 &&
				 std::fread(row, 1, stride, file) == stride;
			for (int x = 0; ok && x < fieldSize; ++x) {
				// Average the source pixels under this screen pixel for smooth lines.
				const int first = x * width / fieldSize;
				const int last = (x + 1) * width / fieldSize;
				std::uint32_t sum[3] = {0, 0, 0};
				for (int sx = first; sx < last; ++sx) {
					for (int channel = 0; channel < 3; ++channel) {
						sum[channel] += row[sx * 3 + channel];
					}
				}
				const std::uint32_t samples = last - first;
				// Settled into the navy background so the path stands out.
				const std::uint32_t blue = (sum[0] / samples * 5 + (color::background & 0xFF) * 3) / 8;
				const std::uint32_t green =
					(sum[1] / samples * 5 + ((color::background >> 8) & 0xFF) * 3) / 8;
				const std::uint32_t red = (sum[2] / samples * 5 + (color::background >> 16) * 3) / 8;
				fieldPixels[y * fieldSize + x] = 0xFF000000 | (red << 16) | (green << 8) | blue;
			}
		}
	}
	std::fclose(file);
	return ok;
}

// Plain tiled field used when the SD card image is not available.
void drawFallbackField() {
	for (int y = 0; y < fieldSize; ++y) {
		for (int x = 0; x < fieldSize; ++x) {
			const bool seam = x % (fieldSize / 6) == 0 || y % (fieldSize / 6) == 0;
			fieldPixels[y * fieldSize + x] = 0xFF000000 | (seam ? color::border : color::surface);
		}
	}
}

// ----------------------------------------------------------------------- state
struct Badge {
	int x; // centre, field pixels
	int y;
	int pointX;
	int pointY;
	int width;
	char text[16];
};

Backend* backend = nullptr;
PathPreview preview;
std::size_t routineIndex = 0;
const autons::Routine* routine = nullptr;
Badge badges[autons::maxWaypoints];
int badgeCount = 0;
bool playing = true;
bool lockedShown = false;
Condition condition{"", color::muted};
int chargePercent = 0;
std::size_t shownStep = static_cast<std::size_t>(-1);
int dirtyX = 0;
int dirtyY = 0;

lv_obj_t* overlay = nullptr;
lv_obj_t* statusLabel = nullptr;
lv_obj_t* routineButtons[autons::maxRoutines];
lv_obj_t* stepCounter = nullptr;
lv_obj_t* stepAction = nullptr;
lv_obj_t* stepDetail = nullptr;
lv_obj_t* progressBar = nullptr;
lv_obj_t* playLabel = nullptr;

float pixelX(float x) { return (x + 72.0f) * (fieldSize - 1) / 144.0f; }
float pixelY(float y) { return (72.0f - y) * (fieldSize - 1) / 144.0f; }

std::uint32_t stepColor(const autons::Step& step) {
	if (step.type == autons::StepType::Turn) {
		return color::violet;
	}
	return step.forwards ? color::accent : color::reverse;
}

// ---------------------------------------------------------------------- badges
// Waypoints that nearly coincide share one badge ("1,3"), then each badge is
// placed on whichever side of its point has the most room.
void layoutBadges() {
	badgeCount = 0;
	for (std::size_t i = 0; i < routine->waypointCount; ++i) {
		const int x = static_cast<int>(std::lround(pixelX(routine->waypoints[i].x)));
		const int y = static_cast<int>(std::lround(pixelY(routine->waypoints[i].y)));
		char name[8];
		if (i == 0) {
			std::snprintf(name, sizeof(name), "S");
		} else {
			std::snprintf(name, sizeof(name), "%u", static_cast<unsigned>(i));
		}
		Badge* shared = nullptr;
		for (int b = 0; b < badgeCount; ++b) {
			const int dx = badges[b].pointX - x;
			const int dy = badges[b].pointY - y;
			if (dx * dx + dy * dy <= 25) {
				shared = &badges[b];
				break;
			}
		}
		if (shared != nullptr) {
			const std::size_t length = std::strlen(shared->text);
			std::snprintf(shared->text + length, sizeof(shared->text) - length, ",%s", name);
		} else {
			Badge& badge = badges[badgeCount++];
			badge.pointX = x;
			badge.pointY = y;
			std::snprintf(badge.text, sizeof(badge.text), "%s", name);
		}
	}

	constexpr int height = 13;
	constexpr int directions[8][2] = {{0, -1}, {1, -1}, {-1, -1}, {1, 0},
									  {-1, 0}, {1, 1},  {-1, 1},  {0, 1}};
	for (int b = 0; b < badgeCount; ++b) {
		Badge& badge = badges[b];
		badge.width = 7 + 6 * static_cast<int>(std::strlen(badge.text));
		long bestScore = -1;
		for (int reach = 0; reach < 2; ++reach) {
			for (const auto& direction : directions) {
				const int x = badge.pointX + direction[0] * (badge.width / 2 + 6 + reach * 6);
				const int y = badge.pointY + direction[1] * (height / 2 + 7 + reach * 6);
				long score = reach * 20;
				if (x - badge.width / 2 < 1 || x + badge.width / 2 > fieldSize - 2 ||
					y - height / 2 < 1 || y + height / 2 > fieldSize - 2) {
					score += 100000;
				}
				for (int other = 0; other < b; ++other) {
					const int overlapX = (badge.width + badges[other].width) / 2 + 1 -
										 std::abs(x - badges[other].x);
					const int overlapY = height + 1 - std::abs(y - badges[other].y);
					if (overlapX > 0 && overlapY > 0) {
						score += 100 + overlapX * overlapY * 10;
					}
				}
				for (int other = 0; other < badgeCount; ++other) {
					if (std::abs(x - badges[other].pointX) < badge.width / 2 + 4 &&
						std::abs(y - badges[other].pointY) < height / 2 + 4) {
						score += 400;
					}
				}
				// Prefer spots that do not cover the path itself.
				for (std::size_t i = 0; i < preview.count(); ++i) {
					const PreviewPose a = preview.stepStart(i);
					const PreviewPose c = preview.stepEnd(i);
					for (int s = 1; s < 10; ++s) {
						const float px = pixelX(a.x + (c.x - a.x) * s / 10);
						const float py = pixelY(a.y + (c.y - a.y) * s / 10);
						if (std::fabs(px - x) < badge.width / 2.0f + 1 &&
							std::fabs(py - y) < height / 2.0f + 1) {
							score += 15;
						}
					}
				}
				if (bestScore < 0 || score < bestScore) {
					bestScore = score;
					badge.x = x;
					badge.y = y;
				}
			}
		}
	}
}

// --------------------------------------------------------------------- drawing
void drawLine(lv_layer_t* layer, float x0, float y0, float x1, float y1,
			  std::uint32_t value, int width, lv_opa_t opacity = LV_OPA_COVER) {
	lv_draw_line_dsc_t line;
	lv_draw_line_dsc_init(&line);
	line.p1.x = static_cast<lv_value_precise_t>(std::lround(x0));
	line.p1.y = static_cast<lv_value_precise_t>(std::lround(y0));
	line.p2.x = static_cast<lv_value_precise_t>(std::lround(x1));
	line.p2.y = static_cast<lv_value_precise_t>(std::lround(y1));
	line.color = hex(value);
	line.width = width;
	line.opa = opacity;
	line.round_start = 1;
	line.round_end = 1;
	lv_draw_line(layer, &line);
}

void drawRect(lv_layer_t* layer, int centerX, int centerY, int width, int height,
			  std::uint32_t fill, std::uint32_t outline, int radius) {
	lv_draw_rect_dsc_t rect;
	lv_draw_rect_dsc_init(&rect);
	rect.bg_color = hex(fill);
	rect.border_color = hex(outline);
	rect.border_width = 1;
	rect.radius = radius;
	lv_area_t area;
	area.x1 = centerX - width / 2;
	area.y1 = centerY - height / 2;
	area.x2 = area.x1 + width - 1;
	area.y2 = area.y1 + height - 1;
	lv_draw_rect(layer, &rect, &area);
}

void drawTriangle(lv_layer_t* layer, const float (&points)[3][2], std::uint32_t fill) {
	lv_draw_triangle_dsc_t triangle;
	lv_draw_triangle_dsc_init(&triangle);
	for (int i = 0; i < 3; ++i) {
		triangle.p[i].x = static_cast<lv_value_precise_t>(std::lround(points[i][0]));
		triangle.p[i].y = static_cast<lv_value_precise_t>(std::lround(points[i][1]));
	}
	triangle.bg_color = hex(fill);
	triangle.bg_opa = LV_OPA_COVER;
	lv_draw_triangle(layer, &triangle);
}

void drawRobot(lv_layer_t* layer, int originX, int originY) {
	const PreviewPose pose = preview.pose();
	const float centerX = originX + pixelX(pose.x);
	const float centerY = originY + pixelY(pose.y);
	const float radians = pose.heading * pi / 180.0f;
	const float forwardX = std::sin(radians);
	const float forwardY = -std::cos(radians);
	const float sideX = -forwardY;
	const float sideY = forwardX;
	constexpr float half = 9;
	auto point = [&](float forward, float side, float (&out)[2]) {
		out[0] = centerX + forwardX * forward + sideX * side;
		out[1] = centerY + forwardY * forward + sideY * side;
	};
	float corner[4][2];
	point(half, -half, corner[0]);
	point(half, half, corner[1]);
	point(-half, half, corner[2]);
	point(-half, -half, corner[3]);
	const float first[3][2] = {{corner[0][0], corner[0][1]},
							   {corner[1][0], corner[1][1]},
							   {corner[2][0], corner[2][1]}};
	const float second[3][2] = {{corner[0][0], corner[0][1]},
								{corner[2][0], corner[2][1]},
								{corner[3][0], corner[3][1]}};
	drawTriangle(layer, first, color::raised);
	drawTriangle(layer, second, color::raised);
	for (int i = 0; i < 4; ++i) {
		drawLine(layer, corner[i][0], corner[i][1], corner[(i + 1) % 4][0],
				 corner[(i + 1) % 4][1], color::text, 2);
	}
	// Arrow head marks the front of the robot.
	float arrow[3][2];
	point(half - 1, 0, arrow[0]);
	point(-3, -5, arrow[1]);
	point(-3, 5, arrow[2]);
	drawTriangle(layer, arrow, color::accent);
}

void drawOverlay(lv_event_t* event) {
	lv_layer_t* layer = lv_event_get_layer(event);
	lv_area_t bounds;
	lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(event)), &bounds);
	const int ox = bounds.x1;
	const int oy = bounds.y1;
	const std::size_t current = preview.currentStep();

	// Three weights: legs still to come are faint, the one in progress is clearer,
	// and what has been driven is solid. A dark casing keeps each readable over
	// the field picture.
	for (int pass = 0; pass < 2; ++pass) {
		for (std::size_t i = 0; i < preview.count(); ++i) {
			const autons::Step& step = routine->steps[i];
			if (step.type != autons::StepType::Move || (pass == 1 && i > current)) {
				continue;
			}
			const PreviewPose from = preview.stepStart(i);
			const PreviewPose to = (pass == 1 && i == current) ? preview.pose() : preview.stepEnd(i);
			const lv_opa_t opacity = pass == 1 ? LV_OPA_COVER : i == current ? LV_OPA_70 : LV_OPA_30;
			const float x0 = ox + pixelX(from.x);
			const float y0 = oy + pixelY(from.y);
			const float x1 = ox + pixelX(to.x);
			const float y1 = oy + pixelY(to.y);
			const int width = pass == 1 ? 3 : 2;
			drawLine(layer, x0, y0, x1, y1, color::background, width + 2, opacity);
			drawLine(layer, x0, y0, x1, y1, stepColor(step), width, opacity);
		}
	}

	const autons::Step& step = routine->steps[current];
	std::size_t reached = 0;
	for (std::size_t i = 0; i < preview.count(); ++i) {
		const bool done = i < current || preview.finished();
		if (done && routine->steps[i].type == autons::StepType::Move) {
			reached |= static_cast<std::size_t>(1) << routine->steps[i].waypoint;
		}
	}

	for (int b = 0; b < badgeCount; ++b) {
		const Badge& badge = badges[b];
		drawLine(layer, ox + badge.pointX, oy + badge.pointY, ox + badge.x, oy + badge.y,
				 color::steel, 1);
		drawRect(layer, ox + badge.pointX, oy + badge.pointY, 5, 5, color::text,
				 color::background, LV_RADIUS_CIRCLE);
	}
	// A ring on the point being driven to.
	if (step.type == autons::StepType::Move && !preview.finished()) {
		const autons::Waypoint& goal = routine->waypoints[step.waypoint];
		lv_draw_arc_dsc_t ring;
		lv_draw_arc_dsc_init(&ring);
		ring.center.x = ox + static_cast<int>(std::lround(pixelX(goal.x)));
		ring.center.y = oy + static_cast<int>(std::lround(pixelY(goal.y)));
		ring.radius = 7;
		ring.width = 2;
		ring.color = hex(stepColor(step));
		ring.start_angle = 0;
		ring.end_angle = 360;
		lv_draw_arc(layer, &ring);
	}

	drawRobot(layer, ox, oy);

	// Violet ring while turning in place.
	if (step.type == autons::StepType::Turn && !preview.finished()) {
		const PreviewPose pose = preview.pose();
		lv_draw_arc_dsc_t arc;
		lv_draw_arc_dsc_init(&arc);
		arc.center.x = ox + static_cast<int>(std::lround(pixelX(pose.x)));
		arc.center.y = oy + static_cast<int>(std::lround(pixelY(pose.y)));
		arc.radius = 15;
		arc.width = 2;
		arc.color = hex(color::violet);
		// LVGL measures from +x; robot headings are measured from +y.
		const float start = preview.stepStart(current).heading;
		const float low = std::fmin(start, pose.heading);
		const float sweep = std::fabs(pose.heading - start);
		if (sweep >= 1) {
			float angle = std::fmod(low - 90, 360.0f);
			if (angle < 0) {
				angle += 360;
			}
			arc.start_angle = angle;
			arc.end_angle = std::fmod(angle + sweep, 360.0f);
			lv_draw_arc(layer, &arc);
		}
	}

	// The move after this one, whose point is marked as coming next.
	const autons::Step* upcoming = nullptr;
	for (std::size_t i = current + 1; i < preview.count() && upcoming == nullptr; ++i) {
		if (routine->steps[i].type == autons::StepType::Move) {
			upcoming = &routine->steps[i];
		}
	}
	// Whether a badge stands for the waypoint a move is heading to.
	auto marks = [&](const Badge& badge, const autons::Step& move) {
		return move.type == autons::StepType::Move &&
			   std::abs(pixelX(routine->waypoints[move.waypoint].x) - badge.pointX) <= 5 &&
			   std::abs(pixelY(routine->waypoints[move.waypoint].y) - badge.pointY) <= 5;
	};

	// Numbers go on top so they stay readable as the robot passes. The target is
	// filled, the next one outlined in its colour, visited ones recede.
	for (int b = 0; b < badgeCount; ++b) {
		Badge& badge = badges[b];
		bool visited = false;
		for (std::size_t i = 0; i < routine->waypointCount; ++i) {
			if ((reached >> i & 1) != 0 &&
				std::abs(pixelX(routine->waypoints[i].x) - badge.pointX) <= 5 &&
				std::abs(pixelY(routine->waypoints[i].y) - badge.pointY) <= 5) {
				visited = true;
			}
		}
		const bool target = !preview.finished() && marks(badge, step);
		const bool next = !target && upcoming != nullptr && marks(badge, *upcoming);
		const std::uint32_t outline = target	 ? stepColor(step)
									  : next	 ? stepColor(*upcoming)
									  : visited ? color::border
												: color::muted;
		drawRect(layer, ox + badge.x, oy + badge.y, badge.width, 13,
				 target ? outline : color::background, outline, 3);

		lv_draw_label_dsc_t label;
		lv_draw_label_dsc_init(&label);
		label.font = type::caption();
		label.color = hex(target			? color::background
						  : visited && !next ? color::muted
											: color::text);
		label.align = LV_TEXT_ALIGN_CENTER;
		label.text = badge.text;
		label.text_local = 1;
		lv_area_t area;
		area.x1 = ox + badge.x - badge.width / 2 - 2;
		area.x2 = ox + badge.x + badge.width / 2 + 2;
		area.y1 = oy + badge.y - 6;
		area.y2 = oy + badge.y + 6;
		lv_draw_label(layer, &label, &area);
	}
}

// Marks the rectangle spanning two field points, plus room for the robot.
void invalidateBetween(int x0, int y0, int x1, int y1) {
	lv_area_t bounds;
	lv_obj_get_coords(overlay, &bounds);
	const int reach = static_cast<int>(robotRadius) + 3;
	lv_area_t area;
	area.x1 = bounds.x1 + LV_MIN(x0, x1) - reach;
	area.y1 = bounds.y1 + LV_MIN(y0, y1) - reach;
	area.x2 = bounds.x1 + LV_MAX(x0, x1) + reach;
	area.y2 = bounds.y1 + LV_MAX(y0, y1) + reach;
	lv_obj_invalidate_area(overlay, &area);
}

// ----------------------------------------------------------------------- panel
void showStep() {
	const std::size_t index = preview.currentStep();
	const autons::Step& step = routine->steps[index];
	char text[48];
	std::snprintf(text, sizeof(text), "STEP %u / %u", static_cast<unsigned>(index + 1),
				  static_cast<unsigned>(preview.count()));
	setText(stepCounter, text);
	if (step.type == autons::StepType::Turn) {
		std::snprintf(text, sizeof(text), LV_SYMBOL_REFRESH "  TURN %.0f\xC2\xB0",
					  static_cast<double>(step.heading));
		setText(stepAction, text);
		std::snprintf(text, sizeof(text), "Rotate in place");
	} else {
		std::snprintf(text, sizeof(text), "%s  %s %d",
					  step.forwards ? LV_SYMBOL_UP : LV_SYMBOL_DOWN,
					  step.forwards ? "DRIVE TO" : "BACK TO", step.waypoint);
		setText(stepAction, text);
		const autons::Waypoint& target = routine->waypoints[step.waypoint];
		std::snprintf(text, sizeof(text), "x %.1f   y %.1f   speed %.0f", target.x, target.y,
					  static_cast<double>(step.maxSpeed));
	}
	setText(stepDetail, text);
	setTextColor(stepAction, stepColor(step));
}

// A running autonomous outranks anything wrong with the system.
void showRunState() {
	char text[32];
	std::uint32_t tint = condition.color;
	if (lockedShown) {
		std::snprintf(text, sizeof(text), "Locked");
		tint = color::amber;
	} else if (condition.color == color::muted) {
		// The title leaves room for the charge as a bare number only.
		std::snprintf(text, sizeof(text), "Ready %d%%", chargePercent);
		tint = color::green;
	} else {
		std::snprintf(text, sizeof(text), "%s", condition.text);
	}
	setText(statusLabel, text);
	setTextColor(statusLabel, tint);
}

void refresh() {
	lv_obj_invalidate(overlay);
	shownStep = preview.currentStep();
	showStep();
	lv_bar_set_value(progressBar, static_cast<int>(preview.progress() * 1000), LV_ANIM_OFF);
	const PreviewPose pose = preview.pose();
	dirtyX = static_cast<int>(std::lround(pixelX(pose.x)));
	dirtyY = static_cast<int>(std::lround(pixelY(pose.y)));
}

void loadRoutine(std::size_t index) {
	routineIndex = index;
	routine = &autons::getRoutine(index);
	preview.load(*routine);
	layoutBadges();
	for (std::size_t i = 0; i < autons::routineCount(); ++i) {
		setHighlighted(routineButtons[i], i == index);
		setTextColor(lv_obj_get_child(routineButtons[i], 0),
					 i == index ? color::text : color::muted);
	}
	refresh();
}

void onRoutineClicked(lv_event_t* event) {
	if (backend->autonomousRunning()) {
		return;
	}
	const std::size_t index = reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(event));
	backend->selectRoutine(index);
	playing = true;
	setText(playLabel, LV_SYMBOL_PAUSE);
	loadRoutine(index);
}

void onPlayClicked(lv_event_t*) {
	playing = !playing;
	setText(playLabel, playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
}

void onRestartClicked(lv_event_t*) {
	preview.restart();
	refresh();
}

// Skips to the start of the next step, handy when explaining a route.
void onNextClicked(lv_event_t*) {
	playing = false;
	setText(playLabel, LV_SYMBOL_PLAY);
	const std::size_t start = preview.currentStep();
	if (preview.finished()) {
		preview.restart();
	} else {
		while (preview.currentStep() == start && !preview.finished()) {
			preview.advance(20);
		}
	}
	refresh();
}

void createLegend(lv_obj_t* page, int x, std::uint32_t swatch, const char* text) {
	makeBox(page, x, 224, 8, 8, swatch, 2);
	makeLabel(page, x + 12, 221, type::caption(), color::muted, text);
}
}

void prepareFieldImage(const char* path) {
	haveImage = loadFieldImage(path);
	if (!haveImage) {
		drawFallbackField();
	}
}

void createAutonPage(lv_obj_t* page, Backend& source) {
	backend = &source;
	std::memset(&fieldImage, 0, sizeof(fieldImage));
	fieldImage.header.magic = LV_IMAGE_HEADER_MAGIC;
	fieldImage.header.cf = LV_COLOR_FORMAT_XRGB8888;
	fieldImage.header.w = fieldSize;
	fieldImage.header.h = fieldSize;
	fieldImage.header.stride = fieldSize * 4;
	fieldImage.data_size = sizeof(fieldPixels);
	fieldImage.data = reinterpret_cast<const std::uint8_t*>(fieldPixels);

	makeBox(page, fieldX - 1, fieldY - 1, fieldSize + 2, fieldSize + 2, color::border, 0);
	lv_obj_t* image = lv_image_create(page);
	lv_image_set_src(image, &fieldImage);
	lv_obj_set_pos(image, fieldX, fieldY);
	if (!haveImage) {
		makeLabel(page, fieldX + 6, fieldY + 4, type::caption(),
								   color::muted, LV_SYMBOL_WARNING " No SD field image");
	}

	overlay = makeBox(page, fieldX, fieldY, fieldSize, fieldSize, color::background, 0);
	lv_obj_set_style_bg_opa(overlay, LV_OPA_TRANSP, 0);
	lv_obj_add_event_cb(overlay, drawOverlay, LV_EVENT_DRAW_MAIN, nullptr);

	makeLabel(page, panelX, 9, type::number(), color::text, "Autonomous");
	statusLabel = makeLabel(page, 0, 0, type::body(), color::green, "Ready");
	lv_obj_align(statusLabel, LV_ALIGN_TOP_RIGHT, -8, 11);

	// Two routines get tall buttons; three or four share the same space in a grid.
	const bool grid = autons::routineCount() > 2;
	for (std::size_t i = 0; i < autons::routineCount(); ++i) {
		const int width = grid ? (panelWidth - 4) / 2 : panelWidth;
		const int x = panelX + (grid ? static_cast<int>(i % 2) * (width + 4) : 0);
		const int y = 32 + static_cast<int>(grid ? i / 2 : i) * 36;
		routineButtons[i] = makeButton(
			page, x, y, width, 32, autons::getRoutine(i).name,
			grid ? type::caption() : type::value(), onRoutineClicked,
			reinterpret_cast<void*>(static_cast<std::uintptr_t>(i)));
	}

	lv_obj_t* card = makeBox(page, panelX, 108, panelWidth, 74);
	stepCounter = makeLabel(card, 10, 7, type::caption(), color::muted, "");
	stepAction = makeLabel(card, 10, 24, type::large(), color::text, "");
	stepDetail = makeLabel(card, 10, 48, type::body(), color::muted, "");
	progressBar = lv_bar_create(card);
	lv_obj_set_pos(progressBar, 10, 66);
	lv_obj_set_size(progressBar, panelWidth - 20, 3);
	lv_bar_set_range(progressBar, 0, 1000);
	lv_obj_set_style_bg_color(progressBar, hex(color::border), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(progressBar, LV_OPA_COVER, LV_PART_MAIN);
	lv_obj_set_style_bg_color(progressBar, hex(color::accent), LV_PART_INDICATOR);

	constexpr int controlWidth = (panelWidth - 8) / 3;
	makeButton(page, panelX, 186, controlWidth, 30, LV_SYMBOL_PREV, type::value(),
			   onRestartClicked, nullptr);
	lv_obj_t* playButton = makeButton(page, panelX + controlWidth + 4, 186, controlWidth, 30,
									  LV_SYMBOL_PAUSE, type::value(), onPlayClicked, nullptr);
	makeButton(page, panelX + 2 * (controlWidth + 4), 186, controlWidth, 30, LV_SYMBOL_NEXT,
			   type::value(), onNextClicked, nullptr);
	playLabel = lv_obj_get_child(playButton, 0);

	createLegend(page, panelX + 2, color::accent, "Forward");
	createLegend(page, panelX + 70, color::reverse, "Reverse");
	createLegend(page, panelX + 138, color::violet, "Turn");

	const std::size_t selected = backend->selectedRoutine();
	loadRoutine(selected < autons::routineCount() ? selected : 0);
}

void updateAutonStatus(const SystemStatus& status) {
	condition = systemCondition(status);
	chargePercent = static_cast<int>(status.batteryPercent + 0.5f);
	showRunState();
}

void updateAutonPage(std::uint32_t elapsedMs) {
	const bool locked = backend->autonomousRunning();
	if (locked != lockedShown) {
		lockedShown = locked;
		showRunState();
	}
	const std::size_t selected = backend->selectedRoutine();
	if (selected != routineIndex && selected < autons::routineCount()) {
		loadRoutine(selected);
	}
	// The preview holds still during the real run to leave the CPU to the robot.
	if (!playing || locked) {
		return;
	}
	const bool wasFinished = preview.finished();
	preview.advance(static_cast<float>(elapsedMs));
	if (preview.currentStep() != shownStep || preview.finished() != wasFinished) {
		refresh();
		return;
	}
	// Redraw only what moved: the robot, and the whole line being driven, whose
	// smoothed edges shift slightly as its end point advances.
	const PreviewPose pose = preview.pose();
	const int x = static_cast<int>(std::lround(pixelX(pose.x)));
	const int y = static_cast<int>(std::lround(pixelY(pose.y)));
	const PreviewPose from = preview.stepStart(preview.currentStep());
	invalidateBetween(dirtyX, dirtyY, x, y);
	invalidateBetween(static_cast<int>(std::lround(pixelX(from.x))),
					  static_cast<int>(std::lround(pixelY(from.y))), x, y);
	dirtyX = x;
	dirtyY = y;
	lv_bar_set_value(progressBar, static_cast<int>(preview.progress() * 1000), LV_ANIM_OFF);
}
}
