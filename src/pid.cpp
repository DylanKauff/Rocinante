// Speed control for each wheel (needed for 4.2.2: hold speed + drive straight).
// TODO:
//  - Start with P only: power = KP * (target - measured). Add KI if it can't hold speed under load.
//  - Clamp output to -1..1; reset integral[w] when target changes sign or is 0.
//  - Tune with the wheel off the ground, then on the floor.

#include <Arduino.h>
#include "pid.h"

static const float KP = 0.0;
static const float KI = 0.0;
static const float KD = 0.0;

static float integral[2]  = {0, 0};
static float prevError[2] = {0, 0};

float pidUpdate(Wheel w, float target, float measured, float dt) {
  // TODO
  return 0;
}
