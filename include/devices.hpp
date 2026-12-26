#pragma once

// Devices that the driver controls use. They are created in src/main.cpp.

#include "lemlib/api.hpp"
#include "pros/adi.hpp"
#include "pros/misc.hpp"
#include "pros/motor_group.hpp"

extern pros::adi::Pneumatics claw;
extern pros::MotorGroup liftMotors;
extern pros::Controller controller;
extern lemlib::Chassis chassis;
