#pragma once

// The servo that carries the IR sensor ("turret").
// Angles go from 0 to turretRange(); turretCenter() (half the range) = straight ahead.
// Higher angle = further LEFT (check at lab — if it's mirrored, swap PULSE_MIN_US and
// PULSE_MAX_US in turret.cpp).
void turretSetup();
void turretSetAngle(int deg);   // 0..turretRange()
int  turretAngle();             // last angle we commanded
int  turretRange();             // full travel in degrees (e.g. 270)
int  turretCenter();            // straight ahead (half the range)
