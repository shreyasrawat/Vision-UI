#pragma once

#include <cstddef>

namespace lemlib {
class Chassis;
}

// The building blocks of an autonomous routine. The routines themselves are in
// src/autons.cpp. The Brain preview and the real robot both read the same data.
namespace autons {

constexpr std::size_t maxRoutines = 4;
constexpr std::size_t maxWaypoints = 24;
constexpr std::size_t maxSteps = 48;

enum class StepType { Move, Turn, Mechanism };

// A point on the field, in inches from the centre.
struct Waypoint {
	float x;
	float y;
};

// One action. Build these with move(), turn() and mechanism() in src/autons.cpp.
struct Step {
	StepType type;
	std::size_t waypoint;
	float heading;
	int timeoutMs;
	int maxSpeed;
	bool forwards;
	// Mechanism steps only.
	const char* mechanismName = nullptr;
	int power = 0;
};

// Carries out a mechanism step on the robot.
using MechanismAction = void (*)(const char* name, int power);

struct Routine { // one entry in the Brain's autonomous selector
	const char* name;
	const Waypoint* waypoints;
	std::size_t waypointCount;
	float startHeading;
	const Step* steps;
	std::size_t stepCount;
};

std::size_t routineCount();
const Routine& getRoutine(std::size_t index);
void runSelected(lemlib::Chassis& chassis, std::size_t selected, MechanismAction act);

}