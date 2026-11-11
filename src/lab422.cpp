// Lab 4.2.2 demo: closed-loop wheel speed control.
//   Part A: wheel off the ground holds a slow constant speed; grab it -> PWM goes up.
//   Part B: both wheels under speed control -> robot drives straight.
// Uses only motor / encoder / pid. Built by the "lab422" env (see platformio.ini).
// TODO:
//  - setup(): start Serial, motors, encoders.
//  - loop(): every CONTROL_MS, for each wheel: measure speed -> PID -> motorSet().
//  - Print target, measured speed, and power so you can tune and show it in the video.

#include <Arduino.h>
#include "motor.h"
#include "encoder.h"
#include "pid.h"

static const float TARGET_SPEED = 0;          // counts/s — pick a slow speed
static const unsigned long CONTROL_MS = 20;   // control loop period

void setup() {
  // TODO
}

void loop() {
  // TODO
}
