// IR pan servo: swings the IR sensor left/right. Center angle = straight ahead, higher = more left.
// (If it's mirrored at lab, swap PULSE_MIN_US and PULSE_MAX_US in ir_pan_servo.cpp.)
#pragma once

/// Set up the servo PWM and point straight ahead. Call once in setup().
void irPanSetup();

/// Point the sensor at an angle, 0..irPanRange() degrees.
void irPanSetAngle(int deg);

/// Last angle the servo was told to go to (degrees).
int irPanAngle();

/// Full travel of the servo in degrees (e.g. 270).
int irPanRange();

/// Straight-ahead angle (half the range).
int irPanCenter();
