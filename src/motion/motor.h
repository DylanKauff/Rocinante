#pragma once

enum Wheel { LEFT = 0, RIGHT = 1 };

void motorSetup();
void motorSet(Wheel w, float power);   // power: -1.0 (full reverse) .. 1.0 (full forward)
int  motorDirection(Wheel w);          // last commanded direction: +1 or -1
