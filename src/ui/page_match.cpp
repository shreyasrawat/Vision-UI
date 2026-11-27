// The static screen shown while a match is running: a picture from the SD card.
// The picture is decoded and scaled once at startup, so entering a match reads no
// files and allocates nothing.

// Only the C part of the PNG decoder is used.
#define LODEPNG_NO_COMPILE_CPP
#include "common.hpp"
#include "liblvgl/libs/lodepng/lodepng.h"
#include "ui/ui.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

namespace ui {
namespace {
// Limits keep a wrong file from using up memory.
constexpr long maxFileBytes = 2 * 1024 * 1024;
constexpr std::uint32_t maxSourceWidth = 1024;
constexpr std::uint32_t maxSourceHeight = 600;
// Outer source pixels that are skipped, to hide thin lines left by screenshots.
constexpr int trim = 1;

std::vector<std::uint8_t> file; // PNG bytes, released once decoded
std::uint32_t pixels[screenWidth * screenHeight];
lv_image_dsc_t picture;

std::uint32_t readBigEndian(const std::uint8_t* bytes) {
	return (static_cast<std::uint32_t>(bytes[0]) << 24) |
		   (static_cast<std::uint32_t>(bytes[1]) << 16) |
		   (static_cast<std::uint32_t>(bytes[2]) << 8) | static_cast<std::uint32_t>(bytes[3]);
}

// Shrinks or stretches RGBA `source` to fit the screen, keeping its shape, and
// fills `picture`. Transparent areas become black.
void scaleToScreen(const std::uint8_t* source, int sourceWidth, int sourceHeight) {
	const int usedWidth = sourceWidth - 2 * trim;
	const int usedHeight = sourceHeight - 2 * trim;
	int width = screenWidth;
	int height = usedHeight * screenWidth / usedWidth;
	if (height > screenHeight) {
		height = screenHeight;
		width = usedWidth * screenHeight / usedHeight;
	}
	width = LV_MAX(width, 1);
	height = LV_MAX(height, 1);

	for (int y = 0; y < height; ++y) {
		const int top = trim + y * usedHeight / height;
		const int bottom = LV_MAX(trim + (y + 1) * usedHeight / height, top + 1);
		for (int x = 0; x < width; ++x) {
			const int left = trim + x * usedWidth / width;
			const int right = LV_MAX(trim + (x + 1) * usedWidth / width, left + 1);
			// Average the source pixels under this screen pixel for smooth lines.
			std::uint32_t sum[3] = {0, 0, 0};
			for (int sy = top; sy < bottom; ++sy) {
				for (int sx = left; sx < right; ++sx) {
					const std::uint8_t* pixel = source + (sy * sourceWidth + sx) * 4;
					for (int channel = 0; channel < 3; ++channel) {
						sum[channel] += pixel[channel] * pixel[3] / 255;
					}
				}
			}
			const std::uint32_t samples = (bottom - top) * (right - left);
			pixels[y * width + x] = 0xFF000000 | (sum[0] / samples << 16) |
									(sum[1] / samples << 8) | (sum[2] / samples);
		}
	}

	std::memset(&picture, 0, sizeof(picture));
	picture.header.magic = LV_IMAGE_HEADER_MAGIC;
	picture.header.cf = LV_COLOR_FORMAT_XRGB8888;
	picture.header.w = width;
	picture.header.h = height;
	picture.header.stride = width * 4;
	picture.data_size = width * height * 4;
	picture.data = reinterpret_cast<const std::uint8_t*>(pixels);
}

// Uses LVGL's memory, so this must run where widgets may be created.
bool decodePicture() {
	// A PNG starts with an 8 byte signature, then the IHDR chunk holding the size.
	if (file.size() < 24 || std::memcmp(file.data() + 12, "IHDR", 4) != 0) {
		return false;
	}
	const std::uint32_t width = readBigEndian(file.data() + 16);
	const std::uint32_t height = readBigEndian(file.data() + 20);
	if (width <= 2 * trim || height <= 2 * trim || width > maxSourceWidth ||
		height > maxSourceHeight) {
		return false;
	}
	// LVGL's copy of the decoder returns a draw buffer holding RGBA bytes, not a
	// bare pixel array.
	unsigned char* output = nullptr;
	unsigned decodedWidth = 0;
	unsigned decodedHeight = 0;
	const unsigned error =
		lodepng_decode32(&output, &decodedWidth, &decodedHeight, file.data(), file.size());
	lv_draw_buf_t* decoded = reinterpret_cast<lv_draw_buf_t*>(output);
	const bool ok = error == 0 && decoded != nullptr;
	if (ok) {
		scaleToScreen(decoded->data, static_cast<int>(decodedWidth),
					  static_cast<int>(decodedHeight));
	}
	if (decoded != nullptr) {
		lv_draw_buf_destroy(decoded);
	}
	return ok;
}
}

void prepareMatchImage(const char* path) {
	file.clear();
	std::FILE* source = std::fopen(path, "rb");
	if (source == nullptr) {
		return;
	}
	if (std::fseek(source, 0, SEEK_END) == 0) {
		const long size = std::ftell(source);
		if (size > 0 && size <= maxFileBytes && std::fseek(source, 0, SEEK_SET) == 0) {
			file.resize(size);
			if (std::fread(file.data(), 1, file.size(), source) != file.size()) {
				file.clear();
			}
		}
	}
	std::fclose(source);
}

lv_obj_t* createMatchScreen() {
	lv_obj_t* screen = lv_obj_create(nullptr);
	lv_obj_set_style_bg_color(screen, hex(0x000000), 0);
	lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
	lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

	const bool havePicture = decodePicture();
	std::vector<std::uint8_t>().swap(file); // free the PNG bytes
	if (havePicture) {
		lv_obj_t* image = lv_image_create(screen);
		lv_image_set_src(image, &picture);
		lv_obj_center(image);
	} else {
		lv_obj_t* title = makeLabel(screen, 0, 0, &lv_font_montserrat_24, color::text,
									"MATCH MODE");
		lv_obj_align(title, LV_ALIGN_CENTER, 0, -14);
		lv_obj_t* note = makeLabel(screen, 0, 0, &lv_font_montserrat_12, color::muted,
								   LV_SYMBOL_WARNING " No SD match image");
		lv_obj_align(note, LV_ALIGN_CENTER, 0, 18);
	}
	return screen;
}
}
