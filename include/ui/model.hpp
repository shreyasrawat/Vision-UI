#pragma once

// Plain data shared between the robot code and the Brain screen. No PROS or
// LVGL types here, so the screen can also be rendered on a PC.

#include <cstddef>
#include <cstdint>

namespace ui {

// Motor cards shown at once per drive side; more motors go on further pages.
constexpr int motorsPerPage = 3;
constexpr int maxMotorsPerSide = 8;
// Motors of all mechanisms together.
constexpr int maxMechanismMotors = 12;
// Mechanisms that can have a STATS tab of their own.
constexpr int maxOwnTabs = 2;
// Tracking wheels, in this order: vertical, second vertical, horizontal, second.
constexpr int maxPods = 4;
constexpr float lowBatteryPercent = 30;

struct MotorStatus {
	int port = 0;
	bool connected = false;
	float temperatureC = 0;
	float currentA = 0;
	float rpm = 0;
};

struct SensorStatus {
	int port = 0;
	bool connected = false;
	float positionDeg = 0; // rotation sensors only
};

struct SystemStatus {
	MotorStatus left[maxMotorsPerSide];
	MotorStatus right[maxMotorsPerSide];
	int leftCount = 0;
	int rightCount = 0;
	// Motorized mechanisms. Each motor keeps its mechanism's name and its number
	// within that mechanism.
	MotorStatus mechanism[maxMechanismMotors];
	const char* mechanismName[maxMechanismMotors] = {};
	int mechanismNumber[maxMechanismMotors] = {};
	int mechanismMotorCount = 0;
	// Which own tab each motor is on; -1: the shared mechanism tab.
	int mechanismOwnTab[maxMechanismMotors] = {};
	const char* ownTabName[maxOwnTabs] = {};
	int ownTabCount = 0;
	const char* mechanismTab = "Lift"; // shared tab title
	float batteryPercent = 0;
	float batteryVolts = 0;
	float batteryTempC = 0;
	bool hasImu = false;
	SensorStatus imu;
	bool hasPod[maxPods] = {};
	SensorStatus pods[maxPods];
	bool imuCalibrating = false;
	bool controllerConnected = false;
	int controllerBatteryPercent = -1; // -1: unknown
	// Raw IMU readings, valid when it is connected and not calibrating.
	float imuHeading = 0; // degrees
	float imuRotation = 0;
	float imuPitch = 0;
	float imuRoll = 0;
	float x = 0; // inches
	float y = 0;
	float heading = 0; // degrees
};

enum class Loop { Drive = 0, Turn = 1 };
constexpr int loopCount = 2;

struct Gains {
	float kP = 0;
	float kI = 0;
	float kD = 0;
};

// A test has settled once it stays this close to the target (inches, degrees).
constexpr float settleBand[loopCount] = {1.0f, 2.0f};

constexpr int maxPidSamples = 220;

// One recorded PID test. Values are in the direction of travel, so a test that
// drives backwards still plots as a rise toward a positive target.
struct PidRun {
	bool valid = false;    // holds data
	bool complete = false; // finished normally, metrics are meaningful
	Gains gains;
	float target = 0; // inches or degrees
	int count = 0;
	float timeS[maxPidSamples] = {};
	float value[maxPidSamples] = {};
	float overshootPercent = 0;
	float settleTimeS = -1; // -1: never settled
	float finalError = 0;
};

enum class TunerState { Off, Ready, Running };

struct PidView {
	Loop loop = Loop::Drive;
	TunerState state = TunerState::Off;
	Gains gains[loopCount];
	int selectedGain = 0; // 0 = kP, 1 = kI, 2 = kD
	float step = 0.1f;
	PidRun current[loopCount];
	PidRun previous[loopCount];
	char message[48] = "";
	std::uint32_t revision = 0; // changes whenever anything above changes
};

class Backend {
public:
	virtual ~Backend() = default;
	virtual void readStatus(SystemStatus& out) = 0;
	// Copies into `out` only if the revision differs from out.revision.
	virtual void readPid(PidView& out) = 0;
	virtual std::size_t selectedRoutine() = 0;
	virtual void selectRoutine(std::size_t index) = 0;
	virtual bool autonomousRunning() = 0;
	// True during driver control with field control connected. The screen then
	// shows a static page and stops all updates.
	virtual bool driverMatchRunning() { return false; }
	virtual void toggleTuner() = 0;
	virtual void setTunerLoop(Loop loop) = 0;
};
}
