#include "robot.hpp"

#include "auton_path.hpp"
#include "pid_tuner.hpp"
#include "ui/ui.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace robot {
namespace {
constexpr char fieldImagePath[] = "/usd/override.bmp";
constexpr char matchImagePath[] = "/usd/brainscreen.png";
// The V5 controller drops screen messages sent faster than this over radio.
constexpr std::uint32_t controllerWritePeriodMs = 110;

const Hardware* hardware = nullptr;
std::atomic<std::size_t> selected{0};
pros::Mutex tunerMutex; // guards `pidTuner`, shared with the screen task
tuner::Tuner pidTuner;
bool gainsPending = false;
std::atomic<bool> tunerOn{false};
bool controllerClean = true; // nothing left to write to the controller screen

// During field-controlled play with the tuner off, driver control never touches
// tunerMutex: the field can delete that task at any moment, and a task deleted
// while holding a mutex leaves it locked.
bool tunerIdle() {
	return pros::competition::is_connected() && !tunerOn.load() && controllerClean;
}

bool fieldControl() {
	return pros::competition::is_connected();
}

bool sensorsReady() {
	return hardware->imu.is_installed() && !hardware->imu.is_calibrating() &&
		   hardware->vertical.is_installed() && hardware->horizontal.is_installed();
}

// Returns how many motors of the group fit in `out`.
template <int N>
int readMotors(pros::MotorGroup& group, ui::MotorStatus (&out)[N]) {
	const auto ports = group.get_port_all();
	for (int i = 0; i < N; ++i) {
		ui::MotorStatus status;
		if (i < static_cast<int>(ports.size())) {
			const std::int8_t port = ports[i];
			status.port = std::abs(port);
			const double temperature = pros::c::motor_get_temperature(port);
			status.connected = std::isfinite(temperature) && temperature < 1000;
			if (status.connected) {
				status.temperatureC = static_cast<float>(temperature);
				status.currentA = pros::c::motor_get_current_draw(port) / 1000.0f;
				status.rpm = static_cast<float>(pros::c::motor_get_actual_velocity(port));
			}
		}
		out[i] = status;
	}
	return std::min(N, static_cast<int>(ports.size()));
}

void readPod(pros::Rotation& sensor, ui::SensorStatus& out) {
	out = {sensor.get_port(), sensor.is_installed()};
	if (out.connected) {
		out.positionDeg = sensor.get_position() / 100.0f; // centidegrees
	}
}

class RobotBackend : public ui::Backend {
public:
	void readStatus(ui::SystemStatus& out) override {
		readMotors(hardware->leftMotors, out.left);
		readMotors(hardware->rightMotors, out.right);
		out.batteryPercent = static_cast<float>(pros::battery::get_capacity());
		out.batteryVolts = pros::battery::get_voltage() / 1000.0f;
		out.batteryTempC = static_cast<float>(pros::battery::get_temperature());
		out.liftCount = hardware->liftMotors == nullptr
			? 0 : readMotors(*hardware->liftMotors, out.lift);
		out.imu = {hardware->imu.get_port(), hardware->imu.is_installed()};
		readPod(hardware->vertical, out.verticalRotation);
		readPod(hardware->horizontal, out.horizontalRotation);
		out.imuCalibrating = out.imu.connected && hardware->imu.is_calibrating();
		if (out.imu.connected && !out.imuCalibrating) {
			out.imuHeading = static_cast<float>(hardware->imu.get_heading());
			out.imuRotation = static_cast<float>(hardware->imu.get_rotation());
			out.imuPitch = static_cast<float>(hardware->imu.get_pitch());
			out.imuRoll = static_cast<float>(hardware->imu.get_roll());
		}
		out.controllerConnected = hardware->controller.is_connected() == 1;
		const int controllerCharge = hardware->controller.get_battery_capacity();
		out.controllerBatteryPercent =
			controllerCharge >= 0 && controllerCharge <= 100 ? controllerCharge : -1;
		const lemlib::Pose pose = hardware->chassis.getPose();
		out.x = pose.x;
		out.y = pose.y;
		out.heading = pose.theta;
	}

	void readPid(ui::PidView& out) override {
		tunerMutex.take();
		if (out.revision != pidTuner.view().revision) {
			out = pidTuner.view();
		}
		tunerMutex.give();
	}

	std::size_t selectedRoutine() override { return selected.load(); }

	void selectRoutine(std::size_t index) override {
		if (!autonomousRunning() && index < auton_path::routineCount) {
			selected.store(index);
		}
	}

	bool autonomousRunning() override {
		return pros::competition::is_autonomous() && !pros::competition::is_disabled();
	}

	bool driverMatchRunning() override {
		return pros::competition::is_connected() && !pros::competition::is_disabled() &&
			   !pros::competition::is_autonomous();
	}

	void toggleTuner() override {
		tunerMutex.take();
		pidTuner.toggle(fieldControl());
		tunerOn.store(pidTuner.view().state != ui::TunerState::Off);
		tunerMutex.give();
	}

	void setTunerLoop(ui::Loop loop) override {
		tunerMutex.take();
		pidTuner.setLoop(loop);
		tunerMutex.give();
	}
};

RobotBackend backend;

// LemLib keeps its gains as const members, so a controller is rebuilt in place.
// Only call this while no motion is using it.
void rebuild(lemlib::PID& pid, const ui::Gains& gains, float windupRange) {
	std::destroy_at(&pid);
	// LemLib's chassis always enables sign-flip reset.
	std::construct_at(&pid, gains.kP, gains.kI, gains.kD, windupRange, true);
}

void startTest(const tuner::Command& command, const lemlib::Pose& pose) {
	if (command.loop == ui::Loop::Drive) {
		const float radians = pose.theta * 3.14159265f / 180;
		hardware->chassis.moveToPoint(
			pose.x + std::sin(radians) * command.amount,
			pose.y + std::cos(radians) * command.amount, tuner::driveTimeoutMs,
			{.forwards = command.amount > 0});
	} else {
		hardware->chassis.turnToHeading(pose.theta + command.amount, tuner::turnTimeoutMs);
	}
}

void writeController() {
	static char shown[tuner::controllerLineCount][tuner::controllerLineLength + 1] = {};
	static std::uint32_t lastWrite = 0;
	static int next = 0;
	static bool used = false;

	char lines[tuner::controllerLineCount][tuner::controllerLineLength + 1];
	tunerMutex.take();
	pidTuner.controllerLines(lines);
	const bool on = pidTuner.view().state != ui::TunerState::Off;
	tunerMutex.give();
	// Leave the controller screen alone until the tuner has been used.
	used = used || on;
	if (!used) {
		return;
	}
	controllerClean = !on;
	for (int line = 0; line < tuner::controllerLineCount; ++line) {
		if (std::strcmp(lines[line], shown[line]) != 0) {
			controllerClean = false;
		}
	}
	if (pros::millis() - lastWrite < controllerWritePeriodMs) {
		return;
	}
	for (int attempt = 0; attempt < tuner::controllerLineCount; ++attempt) {
		const int line = (next + attempt) % tuner::controllerLineCount;
		if (std::strcmp(lines[line], shown[line]) != 0) {
			lastWrite = pros::millis();
			if (hardware->controller.set_text(line, 0, lines[line]) == 1) {
				std::strcpy(shown[line], lines[line]);
			}
			next = (line + 1) % tuner::controllerLineCount;
			return;
		}
	}
}
}

void startInterface(const Hardware& source) {
	static const Hardware stored = source;
	hardware = &stored;
	pidTuner.setDefaults(
		{stored.drivePid.kP, stored.drivePid.kI, stored.drivePid.kD},
		{stored.turnPid.kP, stored.turnPid.kI, stored.turnPid.kD});

	ui::prepareFieldImage(fieldImagePath);
	ui::prepareMatchImage(matchImagePath);
	// LVGL has no working lock on PROS, so keep its task from running while the
	// widgets are being built.
	pros::Task self = pros::Task::current();
	const std::uint32_t priority = self.get_priority();
	self.set_priority(TASK_PRIORITY_MAX - 1);
	ui::create(backend);
	self.set_priority(priority);
}

void beginDriverControl() {
	// LemLib runs each motion in its own task, which keeps going after autonomous
	// or a PID test is cut off and would fight the driver for the motors.
	hardware->chassis.cancelAllMotions();
	if (tunerIdle()) {
		return;
	}
	tunerMutex.take();
	pidTuner.interrupt();
	tunerMutex.give();
}

bool updateTuner() {
	if (tunerIdle()) {
		return false;
	}
	pros::Controller& controller = hardware->controller;
	auto held = [&](pros::controller_digital_e_t button) {
		return controller.get_digital(button) == 1;
	};
	const lemlib::Pose pose = hardware->chassis.getPose();

	tuner::Input input;
	input.nowMs = pros::millis();
	input.up = held(pros::E_CONTROLLER_DIGITAL_UP);
	input.down = held(pros::E_CONTROLLER_DIGITAL_DOWN);
	input.left = held(pros::E_CONTROLLER_DIGITAL_LEFT);
	input.right = held(pros::E_CONTROLLER_DIGITAL_RIGHT);
	input.l1 = held(pros::E_CONTROLLER_DIGITAL_L1);
	input.r1 = held(pros::E_CONTROLLER_DIGITAL_R1);
	input.a = held(pros::E_CONTROLLER_DIGITAL_A);
	input.b = held(pros::E_CONTROLLER_DIGITAL_B);
	input.x = held(pros::E_CONTROLLER_DIGITAL_X);
	input.y = held(pros::E_CONTROLLER_DIGITAL_Y);
	input.largestJoystick = std::max(
		std::abs(controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y)),
		std::abs(controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X)));
	input.fieldControl = fieldControl();
	input.sensorsOk = sensorsReady();
	input.inMotion = hardware->chassis.isInMotion();
	input.poseX = pose.x;
	input.poseY = pose.y;
	input.heading = pose.theta;

	tunerMutex.take();
	const tuner::Command command = pidTuner.update(input);
	gainsPending = gainsPending || command.gainsChanged;
	// Static: PidView is too large to copy onto the task stack every loop.
	static ui::Gains gains[ui::loopCount];
	gains[0] = pidTuner.view().gains[0];
	gains[1] = pidTuner.view().gains[1];
	const bool running = pidTuner.testRunning();
	tunerOn.store(pidTuner.view().state != ui::TunerState::Off);
	tunerMutex.give();

	if (command.action == tuner::Action::CancelTest) {
		hardware->chassis.cancelAllMotions();
	}
	if (gainsPending && !hardware->chassis.isInMotion()) {
		rebuild(hardware->chassis.lateralPID, gains[0], hardware->drivePid.windupRange);
		rebuild(hardware->chassis.angularPID, gains[1], hardware->turnPid.windupRange);
		gainsPending = false;
	}
	if (command.action == tuner::Action::StartTest) {
		startTest(command, pose);
	}
	writeController();
	return running || command.action == tuner::Action::CancelTest;
}

void runSelectedAutonomous() {
	const auton_path::Routine& routine = auton_path::routines[selected.load()];
	lemlib::Chassis& chassis = hardware->chassis;
	const auton_path::Waypoint& start = routine.waypoints[0];
	chassis.setPose(start.x, start.y, routine.startHeading);
	for (std::size_t i = 0; i < routine.stepCount; ++i) {
		const auton_path::Step& step = routine.steps[i];
		if (step.type == auton_path::StepType::Turn) {
			chassis.turnToHeading(step.heading, step.timeoutMs);
		} else {
			const auton_path::Waypoint& target = routine.waypoints[step.waypoint];
			chassis.moveToPoint(target.x, target.y, step.timeoutMs,
								{.forwards = step.forwards, .maxSpeed = step.maxSpeed});
		}
	}
}
}
