#pragma once

// Plain data shared between the robot code and the Brain screen. No PROS or
// LVGL types here, so the screen can also be rendered on a PC.

#include <cstddef>
#include <cstdint>

namespace ui {

constexpr int motorsPerSide = 3;
constexpr int maxLiftMotors = 6;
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
	MotorStatus left[motorsPerSide];
	MotorStatus right[motorsPerSide];
	MotorStatus lift[maxLiftMotors];
	int liftCount = 0; // 0: no lift configured
	float batteryPercent = 0;
	float batteryVolts = 0;
	float batteryTempC = 0;
	SensorStatus imu;
	SensorStatus verticalRotation;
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
