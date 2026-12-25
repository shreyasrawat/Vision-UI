#pragma once

// A short history of one reading, so the screen can say how it has changed. It
// holds only values that were actually read.

#include <cstdint>

namespace ui {

class Trend {
public:
	explicit constexpr Trend(std::uint32_t spacingMs) : spacing(spacingMs) {}

	void add(std::uint32_t nowMs, float value) {
		// After a pause in updates (a match) the old samples no longer count.
		if (count > 0 && nowMs - times[count - 1] > 3 * spacing) {
			count = 0;
		}
		if (count > 0 && nowMs - times[count - 1] < spacing) {
			return;
		}
		if (count == size) {
			for (int i = 1; i < size; ++i) {
				times[i - 1] = times[i];
				values[i - 1] = values[i];
			}
			--count;
		}
		times[count] = nowMs;
		values[count] = value;
		++count;
	}

	// Forget everything, for instance when the device is unplugged.
	void clear() { count = 0; }

	// Difference from the oldest sample held, and how long ago that was.
	float change(float value) const { return count == 0 ? 0 : value - values[0]; }
	std::uint32_t age(std::uint32_t nowMs) const { return count == 0 ? 0 : nowMs - times[0]; }

private:
	static constexpr int size = 11; // ten intervals
	std::uint32_t spacing;
	std::uint32_t times[size] = {};
	float values[size] = {};
	int count = 0;
};
}
