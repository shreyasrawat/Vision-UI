// What the robot does during driver control and autonomous. Ports and
// measurements are in src/main.cpp.

#include "main.h"
#include "devices.hpp"
#include "robot.hpp"

// Driver control. L1/L2 work the claw, R1/R2 the lift, left stick drives and
// right stick turns.
void opcontrol() {
	robot::beginDriverControl();
	while (true) {
		if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
			claw.retract();
		} else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
			claw.extend();
		}
		if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
			liftMotors.move(127);
		} else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
			liftMotors.move(-127);
		} else {
			liftMotors.move(0);
		}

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
