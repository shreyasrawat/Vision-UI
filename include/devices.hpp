#pragma once

// Devices that the driver controls use. They are created in src/main.cpp.

#include "robot.hpp"

extern pros::Controller controller;
extern lemlib::Chassis chassis;
extern const std::span<const robot::Mechanism> robotMechanisms;
