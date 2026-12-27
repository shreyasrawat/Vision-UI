#include "autons.hpp"

#include "lemlib/chassis/chassis.hpp"
#include "pros/rtos.hpp"

// ============================================================================
// THIS IS THE FILE WHERE YOU WRITE AUTOS. See docs/AUTONOMOUS.md for a full tutorial.
//
// A routine is two lists:
//   Waypoints: places on the field, {x, y} in inches. (0, 0) is the middle of
//              the field, +x is right and +y is up on the Brain's field picture.
//              Waypoint 0 is where the robot starts.
//   Steps:     what to do, in order. Each is a move(), turn() or mechanism().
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

// Run a mechanism listed in src/main.cpp, after the move before it has finished.
//   name:    the mechanism's name
//   power:   motor: -127 to 127, 0 stops it. piston: 1 extends, 0 retracts
//   pauseMs: how long to wait before the next step
[[maybe_unused]] constexpr Step mechanism(const char* name, int power, int pauseMs = 0) {
	return {StepType::Mechanism, 0, 0, pauseMs, 0, true, name, power};
}

// ---------------------------------------------------------------------------
// SAMPLE AUTO. Change the numbers below to make it yours.
// It drives 24 inches forward, turns to face +x, drives 24 inches, backs up.
// ---------------------------------------------------------------------------

// Places on the field, {x, y} in inches. The first one is where the robot starts.
constexpr Waypoint sampleWaypoints[] = {
	{0, -48},   // 0: start
	{0, -24},   // 1
	{24, -24},  // 2
};

// What to do, in order: move(waypoint, timeoutMs, maxSpeed, forwards) and
// turn(heading, timeoutMs).
constexpr Step sampleSteps[] = {
	move(1, 2000, 60),
	turn(90, 1000),
	move(2, 2000, 60),
	move(1, 2000, 60, false),  // false = drive backwards
	// To run a mechanism from src/main.cpp, add a line like this:
	// mechanism("Lift", 127, 500),
};

// Builds one menu entry and counts the two lists for you. A list that is too
// long for the Brain screen stops the build here.
template <std::size_t WaypointCount, std::size_t StepCount>
constexpr Routine makeRoutine(const char* name, const Waypoint (&waypoints)[WaypointCount],
							  float startHeading, const Step (&steps)[StepCount]) {
	static_assert(WaypointCount <= maxWaypoints, "Too many waypoints in one routine");
	static_assert(StepCount <= maxSteps, "Too many steps in one routine");
	return {name, waypoints, WaypointCount, startHeading, steps, StepCount};
}

// The list shown on the Brain. Each entry is:
//   makeRoutine(name, waypoints, start heading, steps)
constexpr Routine routines[] = {
	makeRoutine("SAMPLE", sampleWaypoints, 0, sampleSteps),
};

static_assert(sizeof(routines) / sizeof(routines[0]) <= maxRoutines,
			  "The Brain menu holds at most maxRoutines routines");

}


std::size_t routineCount() {
	return sizeof(routines) / sizeof(routines[0]);
}

const Routine& getRoutine(std::size_t index) {
	return routines[index < routineCount() ? index : 0];
}

// Runs a routine on the real robot. You only need to change this if you add a
// new kind of step (for example, one that moves the lift).
void runSelected(lemlib::Chassis& chassis, std::size_t selected, MechanismAction act) {
	const Routine& routine = getRoutine(selected);
	const Waypoint& start = routine.waypoints[0];
	// Tell odometry where the robot is starting, so place it there on the field.
	chassis.setPose(start.x, start.y, routine.startHeading);
	for (std::size_t i = 0; i < routine.stepCount; ++i) {
		const Step& step = routine.steps[i];
		if (step.type == StepType::Mechanism) {
			// Motions run in the background, so wait for the last one first.
			chassis.waitUntilDone();
			act(step.mechanismName, step.power);
			pros::delay(step.timeoutMs);
		} else if (step.type == StepType::Turn) {
			chassis.turnToHeading(step.heading, step.timeoutMs);
		} else {
			const Waypoint& target = routine.waypoints[step.waypoint];
			chassis.moveToPoint(target.x, target.y, step.timeoutMs,
								{.forwards = step.forwards, .maxSpeed = static_cast<float>(step.maxSpeed)});
		}
	}
}

}