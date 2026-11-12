// Turns (speed, turn) into left/right wheel targets and runs the PID loop.
// TODO:
//  - diffDriveSet(): convert speed + turn into target[LEFT] and target[RIGHT].
//  - diffDriveUpdate(): every CONTROL_MS, for each wheel: encoderSpeed -> pidUpdate -> hbridgeSet.
//  - Final project R4/R33: if stamina is 0 (benched), force the motors to 0 no matter what.

#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "drivetrain/hbridge.h"
#include "drivetrain/encoder.h"
#include "drivetrain/pid.h"

static const unsigned long CONTROL_MS = 20;   // PID rate (50 Hz)

static float target[2] = {0, 0};             // counts/s, {LEFT, RIGHT}
static unsigned long lastControl = 0;

void diffDriveSetup() {
  hbridgeSetup();
  encoderSetup();
}

void diffDriveSet(float speed, float turn) {
  target[LEFT] = speed - turn;
  target[RIGHT] =  speed + turn;
}

void diffDriveStop() {
  diffDriveSet(0, 0);
}

// Same loop as lab422.cpp, but each wheel chases its own target[w].
void diffDriveUpdate() {
  unsigned long now = millis();

  if (now - lastControl >= CONTROL_MS) {
    float dt = (now - lastControl) / 1e3;   // ms -> seconds
    lastControl = now;

    for (int i = 0; i < 2; i++) {
      Wheel w = (Wheel)i;
      float speed = encoderSpeed(w);
      float power = pidUpdate(w, target[w], speed, dt);
      hbridgeSet(w, power);
    }
  }
}
