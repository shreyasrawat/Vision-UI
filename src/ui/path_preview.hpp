#pragma once

// Turns a routine into a timeline the Brain screen can animate. This is an
// illustration of the planned targets, not a physics simulation: the robot
// travels in straight lines between waypoints.

#include "autons.hpp"

#include <cmath>
#include <cstddef>

namespace ui {

struct PreviewPose {
	float x;
	float y;
	float heading; // degrees, 0 = +y, clockwise
};

class PathPreview {
public:
	static constexpr std::size_t maxSteps = autons::maxSteps;
	static constexpr float endPauseMs = 1500;

	void load(const autons::Routine& source) {
		routine = &source;
		stepCount = source.stepCount < maxSteps ? source.stepCount : maxSteps;
		PreviewPose pose{static_cast<float>(source.waypoints[0].x),
						 static_cast<float>(source.waypoints[0].y), source.startHeading};
		totalMs = 0;
		for (std::size_t i = 0; i < stepCount; ++i) {
			const autons::Step& step = source.steps[i];
			Segment& segment = segments[i];
			segment.from = pose;
			segment.to = pose;
			if (step.type == autons::StepType::Mechanism) {
				segment.alignMs = 0;
				segment.durationMs = 600.0f + step.timeoutMs; // the robot holds still
			} else if (step.type == autons::StepType::Turn) {
				segment.to.heading = pose.heading + shortestTurn(pose.heading, step.heading);
				segment.alignMs = 0;
				segment.durationMs = 350 + std::fabs(segment.to.heading - pose.heading) * 4.0f;
			} else {
				const autons::Waypoint& target = source.waypoints[step.waypoint];
				segment.to.x = static_cast<float>(target.x);
				segment.to.y = static_cast<float>(target.y);
				const float dx = segment.to.x - pose.x;
				const float dy = segment.to.y - pose.y;
				const float distance = std::sqrt(dx * dx + dy * dy);
				float travel = pose.heading;
				if (distance > 0.5f) {
					travel = std::atan2(dx, dy) * 180.0f / 3.14159265f;
					if (!step.forwards) {
						travel += 180;
					}
				}
				const float change = shortestTurn(pose.heading, travel);
				segment.to.heading = pose.heading + change;
				segment.alignMs = std::fabs(change) * 2.0f;
				segment.durationMs =
					segment.alignMs + 300 + distance / (45.0f * step.maxSpeed / 127.0f) * 1000;
			}
			segment.startMs = totalMs;
			totalMs += segment.durationMs;
			pose = segment.to;
		}
		restart();
	}

	void restart() { timeMs = 0; }

	void advance(float elapsedMs) {
		timeMs += elapsedMs;
		if (timeMs > totalMs + endPauseMs) {
			timeMs = 0;
		}
	}

	std::size_t count() const { return stepCount; }

	// Index of the step being shown; stays on the last one during the end pause.
	std::size_t currentStep() const {
		for (std::size_t i = 0; i < stepCount; ++i) {
			if (timeMs < segments[i].startMs + segments[i].durationMs) {
				return i;
			}
		}
		return stepCount == 0 ? 0 : stepCount - 1;
	}

	bool finished() const { return timeMs >= totalMs; }

	float progress() const {
		return totalMs <= 0 ? 0 : (timeMs >= totalMs ? 1.0f : timeMs / totalMs);
	}

	PreviewPose pose() const {
		const Segment& segment = segments[currentStep()];
		const float local = clamp(timeMs - segment.startMs, 0, segment.durationMs);
		PreviewPose result = segment.from;
		if (routine->steps[currentStep()].type == autons::StepType::Mechanism) {
			return result;
		}
		if (routine->steps[currentStep()].type == autons::StepType::Turn) {
			const float t = ease(local / segment.durationMs);
			result.heading += (segment.to.heading - segment.from.heading) * t;
			return result;
		}
		const float align = segment.alignMs <= 0 ? 1 : clamp(local / segment.alignMs, 0, 1);
		result.heading += (segment.to.heading - segment.from.heading) * ease(align);
		const float drive = ease(clamp(
			(local - segment.alignMs) / (segment.durationMs - segment.alignMs), 0, 1));
		result.x += (segment.to.x - segment.from.x) * drive;
		result.y += (segment.to.y - segment.from.y) * drive;
		return result;
	}

	PreviewPose stepStart(std::size_t i) const { return segments[i].from; }
	PreviewPose stepEnd(std::size_t i) const { return segments[i].to; }

private:
	struct Segment {
		PreviewPose from;
		PreviewPose to;
		float startMs;
		float alignMs;
		float durationMs;
	};

	static float clamp(float value, float low, float high) {
		return value < low ? low : (value > high ? high : value);
	}
	static float ease(float t) { return t * t * (3 - 2 * t); }
	static float shortestTurn(float from, float to) {
		float change = std::fmod(to - from, 360.0f);
		if (change > 180) {
			change -= 360;
		} else if (change < -180) {
			change += 360;
		}
		return change;
	}

	const autons::Routine* routine = nullptr;
	Segment segments[maxSteps] = {};
	std::size_t stepCount = 0;
	float totalMs = 0;
	float timeMs = 0;
};
}
