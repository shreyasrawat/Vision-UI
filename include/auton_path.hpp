#pragma once

#include <cstddef>

namespace auton_path {
struct FarSide2Waypoint {
	double x;
	double y;
};
struct NearSide2Waypoint {
	double x;
	double y;
};

constexpr NearSide2Waypoint nearSide2Waypoints[] = {
	{-68.786, 0},
	{-47.144, 0},
	{-47.877, -23.653},
	{-47.877, 0},
	{-23.851, -22.185},
	{-43.659, -23.102},
	{-23.851, -22.185},
	{-47.144, -47.313},
	{-47.511, -27.321}
};

constexpr FarSide2Waypoint farSide2Waypoints[] = {
	{0, -71.256},
	{0, -47.717},
	{-19.303, -47.35},
	{0, -47.717},
	{-23.041, -67.128},
	{-23.436, -51.211},
	{0, -47.717},
	{23.974, -69.077},
	{23.142, -51.166}
};

constexpr std::size_t nearSide2WaypointCount = sizeof(nearSide2Waypoints) / sizeof(nearSide2Waypoints[0]);
static_assert(nearSide2WaypointCount >= 2, "The autonomous route needs a start and goal waypoint");
}
