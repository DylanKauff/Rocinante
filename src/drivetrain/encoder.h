// Wheel encoders: counts photointerrupter pulses and turns them into wheel speed.
#pragma once
#include "drivetrain/hbridge.h"

/// Start the hardware pulse counters on the encoder pins. Call once in setup().
void encoderSetup();

/// Total pulses counted since power-on (+ forward, - reverse).
long encoderCount(Wheel w);

/// Wheel speed in counts per second, measured since the LAST call. Call from one place only.
float encoderSpeed(Wheel w);
