#include "main.h"
#include "robot.hpp"
#include "lemlib/chassis/chassis.hpp"
#include "lemlib/chassis/trackingWheel.hpp"
#include "pros/abstract_motor.hpp"
#include "lemlib/api.hpp"
#include "pros/misc.h"
#include "pros/misc.hpp"

pros::MotorGroup leftMotors({1,2,3}, pros::MotorGearset::blue);
pros::MotorGroup rightMotors({4,5,6}, pros::MotorGearset::blue);

pros::Rotation vertical(7);
pros::Rotation horizontal(8);

pros::Imu imu(9);

pros::Controller Master(pros::E_CONTROLLER_MASTER);

lemlib::Drivetrain drivetrain(
	&leftMotors,
	&rightMotors,
	11,
	lemlib::Omniwheel::NEW_275,
	450,
	2
);

lemlib::ControllerSettings lateralPID(
    5,  // proportional gain (kP)
    0,  // integral gain (kI)
    4, // derivative gain (kD)
    0, // anti windup
    0, // small error range, in inches 1
    0, // small error range timeout, in milliseconds 100
    0, // large error range, in inches 3
    0, // large error range timeout, in milliseconds 500
    0 // maximum acceleration (slew) 20
);

lemlib::ControllerSettings angularPID(
    3,  // proportional gain (kP)
    0,  // integral gain (kI)
    24, // derivative gain (kD)
    0, // anti windup
    0.1, // small error range, in inches 1
    1000, // small error range timeout, in milliseconds 100
    0, // large error range, in inches 3
    0, // large error range timeout, in milliseconds 500
    0 // maximum acceleration (slew) 20
);

lemlib::ExpoDriveCurve throttleCurve(
    3,    // joystick deadband out of 127
    20,   // minimum output where drivetrain will move out of 127
    1.02 // expo curve gain
);

lemlib::ExpoDriveCurve steerCurve(
    5,    // joystick deadband out of 127
    10,   // minimum output where drivetrain will move out of 127
    1.02 // expo curve gain
);

lemlib::TrackingWheel verticalOdom(&vertical, lemlib::Omniwheel::NEW_325, 0);
lemlib::TrackingWheel horizontalOdom(&horizontal, lemlib::Omniwheel::NEW_325, 0);

lemlib::OdomSensors sensors(
	&verticalOdom,
	nullptr,
	&horizontalOdom,
	nullptr,
	&imu
);

lemlib::Chassis chassis(
	drivetrain,
	lateralPID,
	angularPID,
	sensors,
	&throttleCurve,
	&steerCurve
);

void initialize() {
	// The screen starts first so it is visible while the IMU calibrates.
	robot::startInterface({chassis, leftMotors, rightMotors, imu, vertical, horizontal,
						   Master, lateralPID, angularPID});
	chassis.calibrate();
}

void opcontrol() {
	robot::beginDriverControl();
	while (true) {
		// A PID test started from the controller takes over the drivetrain.
		if (!robot::updateTuner()) {
			int leftY = Master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
			int rightX = Master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
			chassis.arcade(leftY, rightX);
		}
		pros::delay(10);
	}
}

// Routines live in include/auton_path.hpp and are picked on the Brain screen.
void autonomous() {
	robot::runSelectedAutonomous();
}

void disabled() {}
