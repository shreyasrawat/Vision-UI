#include "pid_tuner.hpp"

#include <cmath>
#include <cstdio>

namespace tuner {
namespace {
constexpr float steps[] = {0.001f, 0.01f, 0.1f, 1.0f, 10.0f};
constexpr int stepChoices = sizeof(steps) / sizeof(steps[0]);
constexpr float maximumGain = 999;
constexpr std::uint32_t repeatDelayMs = 400;
constexpr std::uint32_t repeatPeriodMs = 100;
constexpr std::uint32_t minimumMotionMs = 150;

float& gainAt(ui::Gains& gains, int index) {
	return index == 0 ? gains.kP : index == 1 ? gains.kI : gains.kD;
}
float gainAt(const ui::Gains& gains, int index) {
	return index == 0 ? gains.kP : index == 1 ? gains.kI : gains.kD;
}
}

void Tuner::setDefaults(const ui::Gains& drive, const ui::Gains& turn) {
	defaults[0] = state.gains[0] = drive;
	defaults[1] = state.gains[1] = turn;
	say("Tuner off");
}

void Tuner::say(const char* text) {
	std::snprintf(state.message, sizeof(state.message), "%s", text);
	changed();
}

void Tuner::toggle(bool fieldControl) {
	if (state.state == ui::TunerState::Running) {
		return; // press B to stop a test first
	}
	if (state.state == ui::TunerState::Ready) {
		state.state = ui::TunerState::Off;
		say("Tuner off. Copy gains into main.cpp to keep them.");
	} else if (fieldControl) {
		say("Unplug field control to use the tuner");
	} else {
		state.state = ui::TunerState::Ready;
		primed = false;
		controllerAlert = "";
		say("Arrows edit, L1/R1 step\nX drive/turn, A test");
	}
}

void Tuner::setLoop(ui::Loop loop) {
	if (state.state != ui::TunerState::Running && state.loop != loop) {
		state.loop = loop;
		controllerAlert = "";
		changed();
	}
}

void Tuner::interrupt() {
	if (state.state == ui::TunerState::Running) {
		cancelTest("Test interrupted");
	}
	primed = false;
}

void Tuner::cancelTest(const char* reason) {
	state.state = ui::TunerState::Ready;
	say(reason);
}

bool Tuner::adjust(int amount) {
	float& gain = gainAt(state.gains[static_cast<int>(state.loop)], state.selectedGain);
	// Round to the nearest 0.001 so repeated steps do not drift.
	float next = std::round((gain + amount * steps[stepIndex]) * 1000.0f) / 1000.0f;
	next = next < 0 ? 0 : (next > maximumGain ? maximumGain : next);
	if (next == gain) {
		return false;
	}
	gain = next;
	controllerAlert = "";
	changed();
	return true;
}

void Tuner::finishTest() {
	const int loop = static_cast<int>(state.loop);
	ui::PidRun& run = state.current[loop];
	const float tolerance = ui::settleBand[loop];
	float peak = 0;
	int lastOutside = -1;
	for (int i = 0; i < run.count; ++i) {
		peak = std::fmax(peak, run.value[i]);
		if (std::fabs(run.value[i] - run.target) > tolerance) {
			lastOutside = i;
		}
	}
	run.overshootPercent = peak > run.target ? (peak - run.target) / run.target * 100 : 0;
	run.settleTimeS = (run.count == 0 || lastOutside == run.count - 1)
		? -1 : run.timeS[lastOutside + 1];
	run.finalError = run.count == 0 ? run.target : run.target - run.value[run.count - 1];
	run.complete = true;
	direction[loop] = -direction[loop];
	state.state = ui::TunerState::Ready;
	say(approximate ? "Approx. result. Next one runs in reverse."
					: "Test complete. Next one runs in reverse.");
}

Command Tuner::update(const Input& input) {
	Command command;
	command.loop = state.loop;

	const Buttons now{input.up, input.down, input.left, input.right, input.l1,
					  input.r1, input.a,    input.b,    input.x,     input.y};
	if (!primed) {
		held = now;
		primed = true;
	}
	const Buttons before = held;
	held = now;
	auto pressed = [&](bool Buttons::* button) { return now.*button && !(before.*button); };

	if (state.state == ui::TunerState::Off) {
		return command;
	}
	if (input.fieldControl) {
		if (state.state == ui::TunerState::Running) {
			command.action = Action::CancelTest;
		}
		state.state = ui::TunerState::Off;
		say("Field control connected: tuner off");
		return command;
	}

	if (state.state == ui::TunerState::Running) {
		if (pressed(&Buttons::b) || input.largestJoystick > joystickCancel) {
			command.action = Action::CancelTest;
			cancelTest("Test cancelled");
			return command;
		}
		if (input.sensorProblem != nullptr) {
			command.action = Action::CancelTest;
			cancelTest("Sensor lost: test stopped");
			return command;
		}
		const int loop = static_cast<int>(state.loop);
		ui::PidRun& run = state.current[loop];
		const std::uint32_t elapsed = input.nowMs - startedAt;
		if (input.nowMs - lastSampleAt >= samplePeriodMs && run.count < ui::maxPidSamples) {
			lastSampleAt = input.nowMs;
			float value;
			if (state.loop == ui::Loop::Drive) {
				const float radians = startHeading * 3.14159265f / 180;
				value = ((input.poseX - startX) * std::sin(radians) +
						 (input.poseY - startY) * std::cos(radians)) * sign;
			} else {
				value = (input.heading - startHeading) * sign;
			}
			run.timeS[run.count] = elapsed / 1000.0f;
			run.value[run.count] = value;
			++run.count;
			changed();
		}
		if (!motionEnded && elapsed >= minimumMotionMs && !input.inMotion) {
			motionEnded = true;
			motionEndedAt = input.nowMs;
		}
		const std::uint32_t limit = static_cast<std::uint32_t>(
			state.loop == ui::Loop::Drive ? driveTimeoutMs : turnTimeoutMs) + 1500;
		if ((motionEnded && input.nowMs - motionEndedAt >= settleRecordMs) ||
			run.count >= ui::maxPidSamples) {
			if (!motionEnded) {
				command.action = Action::CancelTest;
			}
			finishTest();
		} else if (elapsed > limit) {
			command.action = Action::CancelTest;
			cancelTest("Test timed out");
		}
		return command;
	}

	// Ready: edit values.
	if (pressed(&Buttons::up) && state.selectedGain > 0) {
		--state.selectedGain;
		changed();
	}
	if (pressed(&Buttons::down) && state.selectedGain < 2) {
		++state.selectedGain;
		changed();
	}
	if (pressed(&Buttons::l1) && stepIndex > 0) {
		state.step = steps[--stepIndex];
		changed();
	}
	if (pressed(&Buttons::r1) && stepIndex < stepChoices - 1) {
		state.step = steps[++stepIndex];
		changed();
	}
	const int adjustment = (now.right ? 1 : 0) - (now.left ? 1 : 0);
	if (adjustment != 0) {
		if (pressed(&Buttons::right) || pressed(&Buttons::left)) {
			command.gainsChanged |= adjust(adjustment);
			repeatAt = input.nowMs + repeatDelayMs;
		} else if (static_cast<std::int32_t>(input.nowMs - repeatAt) >= 0) {
			command.gainsChanged |= adjust(adjustment);
			repeatAt = input.nowMs + repeatPeriodMs;
		}
	}
	if (pressed(&Buttons::x)) {
		setLoop(state.loop == ui::Loop::Drive ? ui::Loop::Turn : ui::Loop::Drive);
		command.loop = state.loop;
	}
	if (pressed(&Buttons::y)) {
		state.gains[static_cast<int>(state.loop)] = defaults[static_cast<int>(state.loop)];
		command.gainsChanged = true;
		say("Restored the gains from the code");
	}
	if (pressed(&Buttons::a)) {
		if (input.sensorProblem != nullptr) {
			controllerAlert = "SENSOR!";
			say(input.sensorProblem);
		} else if (input.inMotion) {
			say("Robot is still moving");
		} else if (input.largestJoystick > joystickCancel) {
			say("Release the joysticks first");
		} else {
			const int loop = static_cast<int>(state.loop);
			if (state.current[loop].valid && state.current[loop].complete) {
				state.previous[loop] = state.current[loop];
			}
			ui::PidRun& run = state.current[loop];
			run = ui::PidRun{};
			run.valid = true;
			run.gains = state.gains[loop];
			run.target = state.loop == ui::Loop::Drive ? driveTestInches : turnTestDegrees;
			sign = static_cast<float>(direction[loop]);
			startX = input.poseX;
			startY = input.poseY;
			startHeading = input.heading;
			startedAt = input.nowMs;
			lastSampleAt = input.nowMs - samplePeriodMs;
			motionEnded = false;
			controllerAlert = "";
			state.state = ui::TunerState::Running;
			command.action = Action::StartTest;
			command.gainsChanged = true;
			command.loop = state.loop;
			command.amount = run.target * sign;
			approximate = state.loop == ui::Loop::Drive ? input.driveApproximate
														: input.turnApproximate;
			say(approximate ? "Approx. test: B or a joystick stops it"
							: "Testing... B or a joystick stops it");
		}
	}
	return command;
}

void Tuner::controllerLines(char (&lines)[controllerLineCount][controllerLineLength + 1]) const {
	const bool off = state.state == ui::TunerState::Off;
	const int loop = static_cast<int>(state.loop);
	char step[12];
	std::snprintf(step, sizeof(step), "+-%g", static_cast<double>(state.step));
	const char* tags[controllerLineCount] = {
		state.loop == ui::Loop::Drive ? "DRIVE" : "TURN",
		step,
		state.state == ui::TunerState::Running ? "B:STOP"
		: controllerAlert[0] != '\0' ? controllerAlert : "A:TEST"};
	constexpr const char* names[controllerLineCount] = {"kP", "kI", "kD"};
	for (int i = 0; i < controllerLineCount; ++i) {
		char text[48] = "";
		if (!off) {
			std::snprintf(text, sizeof(text), "%c%s %7.3f %s", i == state.selectedGain ? '>' : ' ',
						  names[i], static_cast<double>(gainAt(state.gains[loop], i)), tags[i]);
		}
		// Padding clears whatever was on the line before.
		std::snprintf(lines[i], controllerLineLength + 1, "%-*.*s", controllerLineLength,
					  controllerLineLength, text);
	}
}
}
