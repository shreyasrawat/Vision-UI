#pragma once

// Controller-driven PID tuner logic. It has no PROS dependency: robot.cpp feeds
// it inputs every loop and carries out the command it returns.

#include "ui/model.hpp"

#include <cstdint>

namespace tuner {

constexpr float driveTestInches = 24;
constexpr float turnTestDegrees = 90;
constexpr int driveTimeoutMs = 2500;
constexpr int turnTimeoutMs = 2000;
constexpr std::uint32_t samplePeriodMs = 20;
constexpr std::uint32_t settleRecordMs = 400; // keeps recording after the motion ends
constexpr int joystickCancel = 20;

constexpr int controllerLineCount = 3;
constexpr int controllerLineLength = 19;

struct Input {
	std::uint32_t nowMs = 0;
	// Buttons currently held down.
	bool up = false, down = false, left = false, right = false;
	bool l1 = false, r1 = false, a = false, b = false, x = false, y = false;
	int largestJoystick = 0; // absolute value of the most deflected axis used for driving
	bool fieldControl = false;
	// Null when every configured sensor is ready, else what is wrong.
	const char* sensorProblem = nullptr;
	// True when a test has to rely on the drive motors for that measurement.
	bool driveApproximate = false;
	bool turnApproximate = false;
	bool inMotion = false;
	// Odometry pose.
	float poseX = 0, poseY = 0, heading = 0;
};

enum class Action { None, StartTest, CancelTest };

struct Command {
	Action action = Action::None;
	bool gainsChanged = false; // apply view().gains to the chassis
	ui::Loop loop = ui::Loop::Drive;
	float amount = 0; // signed test distance (inches) or turn (degrees)
};

class Tuner {
public:
	// Gains written in the code; Y restores them.
	void setDefaults(const ui::Gains& drive, const ui::Gains& turn);
	void toggle(bool fieldControl);
	void setLoop(ui::Loop loop);
	// Call when driver control restarts; ends any test that was interrupted.
	void interrupt();
	Command update(const Input& input);
	const ui::PidView& view() const { return state; }
	bool testRunning() const { return state.state == ui::TunerState::Running; }
	void controllerLines(char (&lines)[controllerLineCount][controllerLineLength + 1]) const;

private:
	struct Buttons {
		bool up, down, left, right, l1, r1, a, b, x, y;
	};

	void changed() { ++state.revision; }
	void say(const char* text);
	void finishTest();
	void cancelTest(const char* reason);
	bool adjust(int direction);

	ui::PidView state;
	ui::Gains defaults[ui::loopCount];
	Buttons held{};
	bool primed = false; // ignore buttons already down when the tuner turns on
	int stepIndex = 2;
	std::uint32_t repeatAt = 0;
	int direction[ui::loopCount] = {1, 1}; // tests alternate so the robot returns
	std::uint32_t startedAt = 0;
	std::uint32_t lastSampleAt = 0;
	std::uint32_t motionEndedAt = 0;
	bool motionEnded = false;
	float startX = 0, startY = 0, startHeading = 0, sign = 1;
	const char* controllerAlert = "";
	bool approximate = false; // the running test relies on drive motors
};
}
