#pragma once

#include <cstddef>

namespace lemlib {
class Chassis;
}

namespace autons {

constexpr std::size_t maxRoutines = 4;
constexpr std::size_t maxWaypoints = 24;

enum class StepType { Move, Turn };

struct Waypoint {
	float x;
	float y;
};

struct Step {
	StepType type;
	std::size_t waypoint;
	float heading;
	int timeoutMs;
	int maxSpeed;
	bool forwards;
};

struct Routine {
	const char* name;
	const Waypoint* waypoints;
	std::size_t waypointCount;
	float startHeading;
	const Step* steps;
	std::size_t stepCount;
};

std::size_t routineCount();
const Routine& getRoutine(std::size_t index);
void runSelected(lemlib::Chassis& chassis, std::size_t selected);

}