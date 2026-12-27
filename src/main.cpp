// Robot setup: ports, measurements, PID values and devices. This is the file to
// edit when you move the project to your own robot (see docs/CONFIGURATION.md).
// Driver controls are in src/controls.cpp.

#include "main.h"
#include "devices.hpp"
#include "robot.hpp"
#include "lemlib/api.hpp"

#include <vector>

// ============================================================================
// STEP 1: say what your robot has, and where it is plugged in.
//
// Every port below is a placeholder (0), so nothing will work until you fill in
// your own. Smart ports are numbers 1-21. Put a minus sign in front of a motor
// port (for example -N) if that motor spins the wrong way. The three-wire port
// for pneumatics is a letter, 'A' to 'H'.
//
// See docs/CONFIGURATION.md, and docs/HARDWARE_COMPATIBILITY.md for examples.
// ============================================================================
constexpr const char* ROBOT_NAME = "My Robot"; // printed to the PROS terminal

// Set to false for sensors you don't have. "Vertical" wheels roll forwards and
// backwards, "horizontal" wheels roll sideways.
constexpr bool HAS_IMU = true;
constexpr bool HAS_VERTICAL_WHEEL = true;
constexpr bool HAS_SECOND_VERTICAL_WHEEL = false;
constexpr bool HAS_HORIZONTAL_WHEEL = false;
constexpr bool HAS_SECOND_HORIZONTAL_WHEEL = false;

// Drive motors. Add or remove ports to match your robot (up to 8 per side).
// The gearset is the cartridge colour: red = 100, green = 200, blue = 600 rpm.
constexpr pros::MotorGearset DRIVE_CARTRIDGE = pros::MotorGearset::blue;
pros::MotorGroup leftMotors({0, 0}, DRIVE_CARTRIDGE);  // front, back
pros::MotorGroup rightMotors({0, 0}, DRIVE_CARTRIDGE); // front, back

// Rotation sensors on the tracking wheels.
pros::Rotation vertical(0);
pros::Rotation vertical2(0);
pros::Rotation horizontal(0);
pros::Rotation horizontal2(0);

pros::Imu imu(0);

pros::Controller controller(pros::E_CONTROLLER_MASTER);

// ============================================================================
// Mechanisms: everything besides the drivetrain. Declare the device, then list
// it in `mechanisms` with a name and its buttons. Delete what you don't have.
// motorToggle() starts and stops on a press, and .withTab() gives a motor
// mechanism its own tab on STATS (see docs/CONFIGURATION.md).
// ============================================================================
pros::adi::Pneumatics claw(0, false); // three-wire port letter; starts retracted
pros::MotorGroup liftMotors({0, 0}, pros::MotorGearset::blue);

const std::vector<robot::Mechanism> mechanisms = {
	// L1 retracts the claw, L2 extends it.
	robot::pistonMechanism("claw", claw, pros::E_CONTROLLER_DIGITAL_L1,
						   pros::E_CONTROLLER_DIGITAL_L2),
	// R1 raises the lift, R2 lowers it.
	robot::motorMechanism("Lift", liftMotors, pros::E_CONTROLLER_DIGITAL_R1,
						  pros::E_CONTROLLER_DIGITAL_R2),
};
const std::span<const robot::Mechanism> robotMechanisms{mechanisms};

// ============================================================================
// STEP 2: describe your robot. These numbers decide how far "24 inches" really
// is. They are examples, so measure your own robot.
// ============================================================================
lemlib::Drivetrain drivetrain(
	&leftMotors,
	&rightMotors,
	11,                        // track width: inches between left and right wheels
	lemlib::Omniwheel::NEW_275, // drive wheel size
	450,                       // wheel rpm after gearing
	2                          // horizontal drift (LemLib suggests 2 for all-omni drives)
);

// ============================================================================
// STEP 3: tune PID. lateralPID controls driving, angularPID controls turning.
// Use the PID page on the Brain to try values, then type the good ones here
// (the tuner does not save them). See docs/CONFIGURATION.md.
// ============================================================================
lemlib::ControllerSettings lateralPID(
    10,  // proportional gain (kP)
    0,   // integral gain (kI)
    3,  // derivative gain (kD)
    3,   // anti windup
    1,   // small error range, in inches
    100, // small error range timeout, in milliseconds
    3,   // large error range, in inches
    500, // large error range timeout, in milliseconds
    20    // maximum acceleration (slew, 0 = off)
);

lemlib::ControllerSettings angularPID(
    2,  // proportional gain (kP)
    0,   // integral gain (kI)
    10,  // derivative gain (kD)
    3,   // anti windup
    1,   // small error range, in degrees
    100, // small error range timeout, in milliseconds
    3,   // large error range, in degrees
    500, // large error range timeout, in milliseconds
    0    // maximum acceleration (slew, 0 = off)
);

// Joystick feel during driver control. These do not affect autonomous.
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

// Odometry: how the robot knows where it is. The arguments are the sensor, the
// tracking wheel size, and its offset in inches from the robot's centre (left or
// right for vertical wheels, forward or back for horizontal ones).
// Autos are only as accurate as these and the IMU. Without a vertical wheel,
// LemLib measures distance with the drive motors, which is less accurate.
lemlib::TrackingWheel verticalOdom(&vertical, lemlib::Omniwheel::NEW_325, 0);
lemlib::TrackingWheel verticalOdom2(&vertical2, lemlib::Omniwheel::NEW_325, 0);
lemlib::TrackingWheel horizontalOdom(&horizontal, lemlib::Omniwheel::NEW_325, 0);
lemlib::TrackingWheel horizontalOdom2(&horizontal2, lemlib::Omniwheel::NEW_325, 0);

lemlib::OdomSensors sensors(
	HAS_VERTICAL_WHEEL ? &verticalOdom : nullptr,
	HAS_SECOND_VERTICAL_WHEEL ? &verticalOdom2 : nullptr,
	HAS_HORIZONTAL_WHEEL ? &horizontalOdom : nullptr,
	HAS_SECOND_HORIZONTAL_WHEEL ? &horizontalOdom2 : nullptr,
	HAS_IMU ? &imu : nullptr
);

lemlib::Chassis chassis(
	drivetrain,
	lateralPID,
	angularPID,
	sensors,
	&throttleCurve,
	&steerCurve
);

// Runs once when the program starts.
void initialize() {
	std::printf("Vision UI: %s\n", ROBOT_NAME);
	// The screen starts first so it is visible while the IMU calibrates.
	robot::startInterface({
		.chassis = chassis,
		.leftMotors = leftMotors,
		.rightMotors = rightMotors,
		.controller = controller,
		.drivePid = lateralPID,
		.turnPid = angularPID,
		.imu = HAS_IMU ? &imu : nullptr,
		.vertical = HAS_VERTICAL_WHEEL ? &vertical : nullptr,
		.vertical2 = HAS_SECOND_VERTICAL_WHEEL ? &vertical2 : nullptr,
		.horizontal = HAS_HORIZONTAL_WHEEL ? &horizontal : nullptr,
		.horizontal2 = HAS_SECOND_HORIZONTAL_WHEEL ? &horizontal2 : nullptr,
		.mechanisms = mechanisms,
	});
	chassis.calibrate(); // keep the robot still while this runs
}
