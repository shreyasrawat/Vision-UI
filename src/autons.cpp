#include "autons.hpp"

#include "lemlib/chassis/chassis.hpp"

namespace autons {
namespace {

constexpr Step move(std::size_t waypoint, int timeoutMs, int maxSpeed, bool forwards = true) {
	return {StepType::Move, waypoint, 0, timeoutMs, maxSpeed, forwards};
}

constexpr Step turn(float heading, int timeoutMs) {
	return {StepType::Turn, 0, heading, timeoutMs, 127, true};
}

constexpr Waypoint nearSide2Waypoints[] = {{0, 0}, {-4, 0}};
constexpr Step nearSide2Steps[] = {move(1, 20000, 80, false), turn(90, 20000)};

constexpr Waypoint farSide2Waypoints[] = {
	{0, -71.256}, {0, -47.717}, {-19.303, -47.35}, {0, -47.717},
	{-23.041, -67.128}, {-23.436, -51.211}, {0, -47.717},
	{23.974, -69.077}, {23.142, -51.166}
};

constexpr Step farSide2Steps[] = {
	move(1, 800, 80), turn(-90, 800), move(2, 800, 70), move(3, 800, 80, false),
	turn(-135, 800), move(4, 800, 60), turn(0, 800), move(5, 800, 70),
	move(6, 800, 80, false), turn(135, 800), move(7, 800, 60), turn(0, 800),
	move(8, 800, 70)
};

constexpr Routine routines[] = {
	{"NEAR SIDE 2", nearSide2Waypoints, 2, 180, nearSide2Steps, 2},
	{"FAR SIDE 2", farSide2Waypoints, 9, 0, farSide2Steps, 13},
};

}


std::size_t routineCount() {
	return sizeof(routines) / sizeof(routines[0]);
}

const Routine& getRoutine(std::size_t index) {
	return routines[index < routineCount() ? index : 0];
}

void runSelected(lemlib::Chassis& chassis, std::size_t selected) {
	const Routine& routine = getRoutine(selected);
	const Waypoint& start = routine.waypoints[0];
	chassis.setPose(start.x, start.y, routine.startHeading);
	for (std::size_t i = 0; i < routine.stepCount; ++i) {
		const Step& step = routine.steps[i];
		if (step.type == StepType::Turn) {
			chassis.turnToHeading(step.heading, step.timeoutMs);
		} else {
			const Waypoint& target = routine.waypoints[step.waypoint];
			chassis.moveToPoint(target.x, target.y, step.timeoutMs,
								{.forwards = step.forwards, .maxSpeed = step.maxSpeed});
		}
	}
}

}