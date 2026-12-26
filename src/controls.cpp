// What the robot does during driver control and autonomous. Ports, mechanisms
// and their buttons are in src/main.cpp.

#include "main.h"
#include "devices.hpp"
#include "robot.hpp"

namespace {
bool held(pros::controller_digital_e_t button) {
	return button != robot::noButton && controller.get_digital(button);
}

void driveMechanisms() {
	for (const robot::Mechanism& mechanism : robotMechanisms) {
		// Without buttons, leave it as autonomous left it.
		if (mechanism.first == robot::noButton && mechanism.second == robot::noButton) {
			continue;
		}
		if (mechanism.piston != nullptr) {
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
	while (true) {
		driveMechanisms();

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
