#pragma once

// Connects the robot hardware to the Brain screen and the PID tuner.

#include "lemlib/api.hpp"
#include "main.h"

namespace robot {

// Everything the Brain screen needs from your robot. It is filled in by
// initialize() in src/main.cpp.
struct Hardware {
	lemlib::Chassis& chassis;
	pros::MotorGroup& leftMotors;
	pros::MotorGroup& rightMotors;
	pros::Imu& imu;
	pros::Rotation& vertical;
	pros::Controller& controller;
	const lemlib::ControllerSettings& drivePid;
	const lemlib::ControllerSettings& turnPid;
	// Optional: up to 6 motors shown on the LIFT diagnostics tab.
	pros::MotorGroup* liftMotors = nullptr;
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
