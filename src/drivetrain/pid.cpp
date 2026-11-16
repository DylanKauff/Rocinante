// PID speed controller, one memory slot per wheel. Tune KP/KI/KD at lab.

#include <Arduino.h>
#include "drivetrain/pid.h"

/// Proportional gain: reacts to the error right now.
static const float KP = 0.002;
/// Integral gain: reacts to error that builds up over time.
static const float KI = 0.000001;
/// Derivative gain: reacts to how fast the error changes (usually 0 for wheel speed).
static const float KD = 0.0;

/// Running I term per wheel (already multiplied by KI, capped at ±1).
static float integral[2]  = {0, 0};
/// Error from the previous step per wheel (for the D term).
static float prevError[2] = {0, 0};

float pidUpdate(Wheel w, float target, float measured, float dt) {
  // stopped? clear the memory and output nothing
  if (target == 0) {
    integral[w] = 0;
    prevError[w] = 0;
    return 0;
  }
  if (dt <= 0) return 0;   // never divide by zero

  float error = target - measured;

  // P: react to the error right now
  float p = KP * error;

  // I: add a little of the error every step, capped at ±1 (anti-windup)
  integral[w] += KI * error * dt;
  integral[w] = constrain(integral[w], -1, 1);

  // D: react to how fast the error is changing
  float d = KD * (error - prevError[w]) / dt;
  prevError[w] = error;

  float power = p + integral[w] + d;
  return constrain(power, -1, 1);
}
