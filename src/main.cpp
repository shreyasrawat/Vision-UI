#include "main.h"
#include "robot.hpp"
#include "lemlib/chassis/chassis.hpp"
#include "lemlib/chassis/trackingWheel.hpp"
#include "pros/abstract_motor.hpp"
#include "pros/adi.hpp"
#include "lemlib/api.hpp"
#include "pros/misc.h"
#include "pros/misc.hpp"

// ============================================================================
// STEP 1: tell the code where your devices are plugged in.
//
// Every port below is a placeholder (0), so nothing will work until you fill in
// your own. Smart ports are numbers 1-21. Put a minus sign in front of a motor
// port (for example -N) if that motor spins the wrong way. The three-wire port
// for pneumatics is a letter, 'A' to 'H'.
// ============================================================================
constexpr std::int8_t LEFT_FRONT = 0;   // left side of the drivetrain
constexpr std::int8_t LEFT_MIDDLE = 0;
constexpr std::int8_t LEFT_BACK = 0;
constexpr std::int8_t RIGHT_FRONT = 0;  // right side of the drivetrain
constexpr std::int8_t RIGHT_MIDDLE = 0;
constexpr std::int8_t RIGHT_BACK = 0;
constexpr std::int8_t LIFT_A = 0;       // lift motors
constexpr std::int8_t LIFT_B = 0;
constexpr std::uint8_t ODOM_ROTATION = 0; // rotation sensor on the tracking wheel
constexpr std::uint8_t IMU_PORT = 0;      // inertial sensor
constexpr char CLAW_PISTON = 0;           // three-wire port letter

pros::adi::Pneumatics claw(CLAW_PISTON, false); // false = starts retracted

// The gearset is the cartridge colour in your motors: blue = 600 rpm.
pros::MotorGroup leftMotors({LEFT_FRONT, LEFT_MIDDLE, LEFT_BACK}, pros::MotorGearset::blue);
pros::MotorGroup rightMotors({RIGHT_FRONT, RIGHT_MIDDLE, RIGHT_BACK}, pros::MotorGearset::blue);
pros::MotorGroup liftMotors({LIFT_A, LIFT_B}, pros::MotorGearset::blue);

pros::Rotation vertical(ODOM_ROTATION);

pros::Imu imu(IMU_PORT);

pros::Controller Master(pros::E_CONTROLLER_MASTER);

// ============================================================================
// STEP 2: describe your robot. These numbers decide how far "24 inches" really
// is, so measure them instead of keeping ours.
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
// (the tuner does not save them). See README.md.
// ============================================================================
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
    7.9,  // proportional gain (kP)
    0,  // integral gain (kI)
    35, // derivative gain (kD)
    0, // anti windup
    0.1, // small error range, in inches 1
    1000, // small error range timeout, in milliseconds 100
    0, // large error range, in inches 3
    0, // large error range timeout, in milliseconds 500
    0 // maximum acceleration (slew) 20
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
// tracking wheel size, and its offset in inches left/right of the robot's centre.
// Autos are only as accurate as this and the IMU.
lemlib::TrackingWheel verticalOdom(&vertical, lemlib::Omniwheel::NEW_325, 0);

lemlib::OdomSensors sensors(
	&verticalOdom,
	nullptr,
	nullptr,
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

// Runs once when the program starts.
void initialize() {
	// The screen starts first so it is visible while the IMU calibrates.
	robot::startInterface({chassis, leftMotors, rightMotors, imu, vertical,
						   Master, lateralPID, angularPID, &liftMotors});
	chassis.calibrate(); // keep the robot still while this runs
}

// Driver control. L1/L2 work the claw, R1/R2 the lift, left stick drives and
// right stick turns.
void opcontrol() {
	robot::beginDriverControl();
	while (true) {
		if (Master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
			claw.retract();
		} else if (Master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
			claw.extend();
		}
		if (Master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
			liftMotors.move(127);
		} else if (Master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
			liftMotors.move(-127);
		} else {
			liftMotors.move(0);
		}

		// A PID test started from the controller takes over the drivetrain.
		const bool tunerOwnsDrive = robot::updateTuner();
		if (!tunerOwnsDrive) {
			// A runs the selected auto for practice. This also works during a
			// match, so remove these lines if you don't want that.
			if (Master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A)) {
				robot::runSelectedAutonomous();
			} else {
				int leftY = Master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
				int rightX = Master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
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
