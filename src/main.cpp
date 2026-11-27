#include "main.h"
#include "auton_display.hpp"
#include "auton_path.hpp"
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
	chassis.calibrate();
	auton_display::drawPreview();
}

void opcontrol() {
	auton_display::drawPreview();
	while (true) {
		int leftY = Master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
		int rightX = Master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);

		chassis.arcade(leftY, rightX);
		pros::delay(10);
	}
}

void autonomous() {
	const auton_display::AutonomousRoutine selectedRoutine =
		auton_display::beginAutonomous();

	switch (selectedRoutine) {
		case auton_display::AutonomousRoutine::NearSide2:
			chassis.setPose(auton_path::nearSide2Waypoints[0].x, auton_path::nearSide2Waypoints[0].y, 0);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[1].x, auton_path::nearSide2Waypoints[1].y, 800, {.maxSpeed = 80});
			chassis.turnToHeading(90, 800);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[2].x, auton_path::nearSide2Waypoints[2].y, 800, {.maxSpeed = 70});
			chassis.moveToPoint(auton_path::nearSide2Waypoints[3].x, auton_path::nearSide2Waypoints[3].y, 800, {.forwards = false, .maxSpeed = 80});

			chassis.turnToHeading(45, 800);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[4].x, auton_path::nearSide2Waypoints[4].y, 800, {.maxSpeed = 60});
			chassis.turnToHeading(180, 800);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[5].x, auton_path::nearSide2Waypoints[5].y, 800, {.maxSpeed = 70});
			chassis.moveToPoint(auton_path::nearSide2Waypoints[6].x, auton_path::nearSide2Waypoints[6].y, 800, {.forwards = false, .maxSpeed = 80});
			chassis.turnToHeading(135, 800);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[7].x, auton_path::nearSide2Waypoints[7].y, 800, {.maxSpeed = 60});
			chassis.turnToHeading(270, 800);
			chassis.moveToPoint(auton_path::nearSide2Waypoints[8].x, auton_path::nearSide2Waypoints[8].y, 800, {.maxSpeed = 70});
			break;
		case auton_display::AutonomousRoutine::FarSide2:
			chassis.setPose(auton_path::farSide2Waypoints[0].x, auton_path::farSide2Waypoints[0].y, 0);
			chassis.moveToPoint(auton_path::farSide2Waypoints[1].x, auton_path::farSide2Waypoints[1].y, 800, {.maxSpeed = 80});
			chassis.turnToHeading(-90, 800);
			chassis.moveToPoint(auton_path::farSide2Waypoints[2].x, auton_path::farSide2Waypoints[2].y, 800, {.maxSpeed = 70});
			chassis.moveToPoint(auton_path::farSide2Waypoints[3].x, auton_path::farSide2Waypoints[3].y, 800, {.forwards = false, .maxSpeed = 80});

			chassis.turnToHeading(-135, 800);
			chassis.moveToPoint(auton_path::farSide2Waypoints[4].x, auton_path::farSide2Waypoints[4].y, 800, {.maxSpeed = 60});
			chassis.turnToHeading(0, 800);
			chassis.moveToPoint(auton_path::farSide2Waypoints[5].x, auton_path::farSide2Waypoints[5].y, 800, {.maxSpeed = 70});
			chassis.moveToPoint(auton_path::farSide2Waypoints[6].x, auton_path::farSide2Waypoints[6].y, 800, {.forwards = false, .maxSpeed = 80});
			chassis.turnToHeading(135, 800);
			chassis.moveToPoint(auton_path::farSide2Waypoints[7].x, auton_path::farSide2Waypoints[7].y, 800, {.maxSpeed = 60});
			chassis.turnToHeading(0, 800);
			chassis.moveToPoint(auton_path::farSide2Waypoints[8].x, auton_path::farSide2Waypoints[8].y, 800, {.maxSpeed = 70});
			break;
	}
}

void disabled() {
	auton_display::drawPreview();
}