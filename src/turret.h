#pragma once

// The servo that carries the IR sensor ("turret").
// Angle convention: 90 = straight ahead, 0 = full right, 180 = full left
// (check at lab — if it's mirrored, swap PULSE_MIN_US and PULSE_MAX_US).
void turretSetup();
void turretSetAngle(int deg);   // 0..180
int  turretAngle();             // last angle we commanded
