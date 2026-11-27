#pragma once

// Single source of truth for every autonomous routine.
//
// autonomous() drives these steps and the Brain screen animates the same data,
// so editing a routine here updates both. To add a routine: add its waypoints
// and steps, then add one entry to `routines`.

#include <cstddef>

namespace auton_path {

struct Waypoint {
	double x; // inches, field centre = 0
	double y;
};

enum class StepType { Move, Turn };

struct Step {
	StepType type;
	int waypoint;    // Move: index of the target waypoint
	float heading;   // Turn: target heading in degrees (0 = +y, clockwise)
	int timeoutMs;
	float maxSpeed;  // Move: 0-127
	bool forwards;   // Move: false drives backwards
};

constexpr Step move(int waypoint, float maxSpeed, bool forwards = true, int timeoutMs = 800) {
	return {StepType::Move, waypoint, 0, timeoutMs, maxSpeed, forwards};
}

constexpr Step turn(float heading, int timeoutMs = 800) {
	return {StepType::Turn, 0, heading, timeoutMs, 127, true};
}

struct Routine {
	const char* name;
	const Waypoint* waypoints; // waypoint 0 is the starting position
	std::size_t waypointCount;
	float startHeading;
	const Step* steps;
	std::size_t stepCount;
};

// ---------------------------------------------------------------- Near Side 2
constexpr Waypoint nearSide2Waypoints[] = {
	{-68.786, 0},
	{-47.144, 0},
	{-47.877, -23.653},
	{-47.877, 0},
	{-23.851, -22.185},
	{-43.659, -23.102},
	{-23.851, -22.185},
	{-47.144, -47.313},
	{-47.511, -27.321}
};

constexpr Step nearSide2Steps[] = {
	move(1, 80),
	turn(180),
	move(2, 70),
	move(3, 80, false),
	turn(135),
	move(4, 60),
	turn(-90),
	move(5, 70),
	move(6, 80, false),
	turn(-135),
	move(7, 60),
	turn(0),
	move(8, 70),
};

// ----------------------------------------------------------------- Far Side 2
constexpr Waypoint farSide2Waypoints[] = {
	{0, -71.256},
	{0, -47.717},
	{-19.303, -47.35},
	{0, -47.717},
	{-23.041, -67.128},
	{-23.436, -51.211},
	{0, -47.717},
	{23.974, -69.077},
	{23.142, -51.166}
};

constexpr Step farSide2Steps[] = {
	move(1, 80),
	turn(-90),
	move(2, 70),
	move(3, 80, false),
	turn(-135),
	move(4, 60),
	turn(0),
	move(5, 70),
	move(6, 80, false),
	turn(135),
	move(7, 60),
	turn(0),
	move(8, 70),
};

// -----------------------------------------------------------------------------
template <typename T, std::size_t N>
constexpr std::size_t countOf(const T (&)[N]) {
	return N;
}

constexpr Routine routines[] = {
	{"NEAR SIDE 2", nearSide2Waypoints, countOf(nearSide2Waypoints), 0,
	 nearSide2Steps, countOf(nearSide2Steps)},
	{"FAR SIDE 2", farSide2Waypoints, countOf(farSide2Waypoints), 0,
	 farSide2Steps, countOf(farSide2Steps)},
};
constexpr std::size_t routineCount = countOf(routines);

constexpr std::size_t maxWaypoints = 24;

constexpr bool validRoutines() {
	for (const Routine& routine : routines) {
		if (routine.waypointCount < 2 || routine.waypointCount > maxWaypoints) {
			return false;
		}
		for (std::size_t i = 0; i < routine.stepCount; ++i) {
			const Step& step = routine.steps[i];
			if (step.type == StepType::Move &&
				(step.waypoint < 0 ||
				 step.waypoint >= static_cast<int>(routine.waypointCount) ||
				 step.maxSpeed <= 0 || step.maxSpeed > 127)) {
				return false;
			}
		}
	}
	return true;
}
static_assert(validRoutines(), "A routine has a bad waypoint index, speed, or waypoint count");
static_assert(routineCount >= 1 && routineCount <= 4, "The selector fits one to four routines");
}
