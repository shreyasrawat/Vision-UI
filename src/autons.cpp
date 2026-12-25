#include "autons.hpp"

#include "lemlib/chassis/chassis.hpp"

// ============================================================================
// THIS IS THE FILE WHERE YOU WRITE AUTOS. See README.md for a full tutorial.
//
// A routine is two lists:
//   Waypoints: places on the field, {x, y} in inches. (0, 0) is the middle of
//              the field, +x is right and +y is up on the Brain's field picture.
//              Waypoint 0 is where the robot starts.
//   Steps:     what to do, in order. Each is a move() or a turn().
// Then add one line to routines[] so it shows up on the Brain.
//
// Headings are in degrees: 0 faces +y, 90 faces +x (clockwise).
// ============================================================================
namespace autons {
namespace {

// Drive to a waypoint.
//   waypoint:  index into this routine's waypoint list (the first one is 0)
//   timeoutMs: give up after this long so one stuck move can't stall the auto
//   maxSpeed:  0 to 127
//   forwards:  false to drive there backwards

constexpr Step move(std::size_t waypoint, int timeoutMs, int maxSpeed, bool forwards = true) {
	return {StepType::Move, waypoint, 0, timeoutMs, maxSpeed, forwards};
}

// Turn in place to face a heading. This is an absolute direction on the field,
// not "turn by this much".
constexpr Step turn(float heading, int timeoutMs) {
	return {StepType::Turn, 0, heading, timeoutMs, 127, true};
}

// Example 1: back up 4 inches, then face +x.
constexpr Waypoint nearSide2Waypoints[] = {{0, 0}, {-4, 0}};
constexpr Step nearSide2Steps[] = {move(1, 20000, 80, false), turn(90, 20000)};

// Example 2: a longer route. These coordinates suit our robot and strategy, so
// treat them as a demonstration and write your own.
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

// The list shown on the Brain (4 routines at most). Each entry is:
//   {name, waypoints, number of waypoints, start heading, steps, number of steps}
// The two counts are typed by hand: update them when you add or remove entries.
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

// Runs a routine on the real robot. You only need to change this if you add a
// new kind of step (for example, one that moves the lift).
void runSelected(lemlib::Chassis& chassis, std::size_t selected) {
	const Routine& routine = getRoutine(selected);
	const Waypoint& start = routine.waypoints[0];
	// Tell odometry where the robot is starting, so place it there on the field.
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