#pragma once

// Connects the robot hardware to the Brain screen and the PID tuner.

#include "lemlib/api.hpp"
#include "main.h"
#include "pros/adi.hpp"

#include <span>

namespace robot {

// A mechanism that is not driven by a button, only by autonomous routines.
constexpr pros::controller_digital_e_t noButton = static_cast<pros::controller_digital_e_t>(0);

// Anything besides the drivetrain: a motor group or a piston. Build these with
// motorMechanism() and pistonMechanism() in src/main.cpp.
struct Mechanism {
	const char* name; // used by autonomous steps and the STATS page
	pros::MotorGroup* motors;
	pros::adi::Pneumatics* piston;
	pros::controller_digital_e_t first;  // motor: forward. piston: retract
	pros::controller_digital_e_t second; // motor: reverse. piston: extend
	int power; // motor power from a button, 1 to 127
	bool toggle = false;   // a press starts or stops it, instead of holding
	bool separate = false; // has its own tab on STATS

	// Returns a copy that has its own tab on STATS (motor mechanisms only).
	Mechanism withTab() const {
		Mechanism copy = *this;
		copy.separate = true;
		return copy;
	}
};

inline Mechanism motorMechanism(const char* name, pros::MotorGroup& motors,
								pros::controller_digital_e_t forward = noButton,
								pros::controller_digital_e_t reverse = noButton,
								int power = 127) {
	return {name, &motors, nullptr, forward, reverse, power};
}

// Like motorMechanism(), but one press starts the motors and the next stops
// them. The reverse button does the same in the other direction.
inline Mechanism motorToggle(const char* name, pros::MotorGroup& motors,
							 pros::controller_digital_e_t forward,
							 pros::controller_digital_e_t reverse = noButton,
							 int power = 127) {
	Mechanism mechanism = motorMechanism(name, motors, forward, reverse, power);
	mechanism.toggle = true;
	return mechanism;
}

inline Mechanism pistonMechanism(const char* name, pros::adi::Pneumatics& piston,
								 pros::controller_digital_e_t retract = noButton,
								 pros::controller_digital_e_t extend = noButton) {
	return {name, nullptr, &piston, retract, extend, 0};
}

// Everything the Brain screen needs from your robot. It is filled in by
// initialize() in src/main.cpp. Leave a sensor as nullptr if you don't have it.
struct Hardware {
	lemlib::Chassis& chassis;
	pros::MotorGroup& leftMotors;
	pros::MotorGroup& rightMotors;
	pros::Controller& controller;
	const lemlib::ControllerSettings& drivePid;
	const lemlib::ControllerSettings& turnPid;
	pros::Imu* imu = nullptr;
	// Tracking wheel rotation sensors.
	pros::Rotation* vertical = nullptr;
	pros::Rotation* vertical2 = nullptr;
	pros::Rotation* horizontal = nullptr;
	pros::Rotation* horizontal2 = nullptr;
	std::span<const Mechanism> mechanisms = {};
};

// Shows the Brain interface. Call once from initialize().
void startInterface(const Hardware& hardware);
// Call at the start of opcontrol().
void beginDriverControl();
// Call every opcontrol loop. Returns true while a PID test is driving the
// robot, in which case driver input must not be sent to the drivetrain.
bool updateTuner();
// True while the tuner is switched on. A starts a test then, not the auto.
bool tunerEnabled();
// Runs the routine selected on the Brain.
void runSelectedAutonomous();
}
