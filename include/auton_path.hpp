#pragma once

#include <cstddef>

namespace auton_path {
struct Waypoint {
	double x;
	double y;
};

constexpr Waypoint waypoints[] = {
	{-68.786, 0},
	{-47.144, 0},
	{-47.877, -23.653},
	{-47.877, 0},
	{-23.851, -22.185},
	{-43.659, -23.102},
	{-34.488, -34.29},
	{-47.144, -47.313},
	{-47.511, -27.321}
};

constexpr std::size_t waypointCount = sizeof(waypoints) / sizeof(waypoints[0]);
static_assert(waypointCount >= 2, "The autonomous route needs a start and goal waypoint");
}
