// Wheel encoders: counts photointerrupter pulses and turns them into wheel speed.
#pragma once
#include "drivetrain/hbridge.h"

/// Set up the encoder pins and their interrupts. Call once in setup().
void encoderSetup();

/// Total pulses counted since power-on (+ forward, - reverse).
long encoderCount(Wheel w);

/// Wheel speed in counts per second, measured since the LAST call. Call from one place only.
float encoderSpeed(Wheel w);
