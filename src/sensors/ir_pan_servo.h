#pragma once

// The servo that carries the IR sensor (IR pan servo).
// Angles go from 0 to irPanRange(); irPanCenter() (half the range) = straight ahead.
// Higher angle = further LEFT (check at lab — if it's mirrored, swap PULSE_MIN_US and
// PULSE_MAX_US in pan servo.cpp).
void irPanSetup();
void irPanSetAngle(int deg);   // 0..irPanRange()
int  irPanAngle();             // last angle we commanded
int  irPanRange();             // full travel in degrees (e.g. 270)
int  irPanCenter();            // straight ahead (half the range)
