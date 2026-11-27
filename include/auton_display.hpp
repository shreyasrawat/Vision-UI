#pragma once

namespace auton_display {
enum class AutonomousRoutine {
	NearSide2,
	FarSide2
};

void drawPreview();
void stopPreview();
AutonomousRoutine beginAutonomous();
}
