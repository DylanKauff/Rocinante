// PID controller: picks a motor power that pushes a wheel's speed toward its target.
#pragma once
#include "drivetrain/hbridge.h"

/// One PID step for a wheel. target/measured in counts/s, dt in seconds.
/// Returns motor power -1..1 (feed it to hbridgeSet). target 0 = stop and reset.
float pidUpdate(Wheel w, float target, float measured, float dt);
