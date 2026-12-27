// What the robot does during driver control and autonomous. Ports, mechanisms
// and their buttons are in src/main.cpp.

#include "main.h"
#include "devices.hpp"
#include "robot.hpp"

#include <vector>

namespace {
bool held(pros::controller_digital_e_t button) {
	return button != robot::noButton && controller.get_digital(button);
}

bool pressed(pros::controller_digital_e_t button) {
	return button != robot::noButton && controller.get_digital_new_press(button);
}

// Which way a toggle mechanism is running: 1, -1 or 0. The motors are only
// commanded on a press, so autonomous steps are left alone.
void driveToggle(const robot::Mechanism& mechanism, int& direction) {
	const bool forward = pressed(mechanism.first);
	const bool reverse = pressed(mechanism.second);
	if (!forward && !reverse) {
		return;
	}
	const int wanted = forward ? 1 : -1;
	direction = direction == wanted ? 0 : wanted;
	mechanism.motors->move(direction * mechanism.power);
}

void driveMechanisms(std::vector<int>& directions) {
	for (std::size_t i = 0; i < robotMechanisms.size(); ++i) {
		const robot::Mechanism& mechanism = robotMechanisms[i];
		// Without buttons, leave it as autonomous left it.
		if (mechanism.first == robot::noButton && mechanism.second == robot::noButton) {
			continue;
		}
		if (mechanism.toggle) {
			driveToggle(mechanism, directions[i]);
		} else if (mechanism.piston != nullptr) {
			if (held(mechanism.first)) {
				mechanism.piston->retract();
			} else if (held(mechanism.second)) {
				mechanism.piston->extend();
			}
		} else if (held(mechanism.first)) {
			mechanism.motors->move(mechanism.power);
		} else if (held(mechanism.second)) {
			mechanism.motors->move(-mechanism.power);
		} else {
			mechanism.motors->move(0);
		}
	}
}
}

// Driver control. Left stick drives, right stick turns, and each mechanism
// follows the buttons given to it in src/main.cpp.
void opcontrol() {
	robot::beginDriverControl();
	std::vector<int> directions(robotMechanisms.size(), 0);
	while (true) {
		driveMechanisms(directions);

		// A PID test started from the controller takes over the drivetrain.
		const bool tunerOwnsDrive = robot::updateTuner();
		if (!tunerOwnsDrive) {
			// A runs the selected auto for practice. This also works during a
			// match, so remove these lines if you don't want that. While the
			// tuner is on, A belongs to the tuner, even if it refuses a test.
			const bool aPressed =
				controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A);
			if (aPressed && !robot::tunerEnabled()) {
				robot::runSelectedAutonomous();
				// The routine may have moved them, so start the toggles afresh.
				directions.assign(directions.size(), 0);
			} else {
				int leftY = controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
				int rightX = controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
				chassis.arcade(leftY, rightX);
			}
		}
		pros::delay(10);
	}
}

// Runs during the autonomous period. You normally don't edit this: write your
// routines in src/autons.cpp and pick one on the Brain screen.
void autonomous() {
	robot::runSelectedAutonomous();
}

void disabled() {}
