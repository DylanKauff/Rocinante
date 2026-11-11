// Turns (speed, turn) into left/right wheel targets and runs the PID loop.
// TODO:
//  - driveSet(): convert speed + turn into target[LEFT] and target[RIGHT].
//  - driveUpdate(): every CONTROL_MS, for each wheel: encoderSpeed -> pidUpdate -> motorSet.
//  - Final project R4/R33: if stamina is 0 (benched), force the motors to 0 no matter what.

#include <Arduino.h>
#include "drive.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"

static const unsigned long CONTROL_MS = 20;   // PID rate (50 Hz)

static float target[2] = {0, 0};             // counts/s, {LEFT, RIGHT}
static unsigned long lastControl = 0;

void driveSetup() {
  motorSetup();
  encoderSetup();
}

void driveSet(float speed, float turn) {
  // TODO
}

void driveStop() {
  driveSet(0, 0);
}

void driveUpdate() {
  // TODO
}
