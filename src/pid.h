#pragma once
#include "motor.h"

// returns motor power -1..1 to drive measured speed toward target
float pidUpdate(Wheel w, float target, float measured, float dt);
