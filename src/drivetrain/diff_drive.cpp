// Differential drive: (speed, turn) -> left/right targets; every 20 ms: encoder -> PID -> motor.
// TODO (final project R4/R33): if stamina is 0 (benched), force the motors to 0.

#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "drivetrain/hbridge.h"
#include "drivetrain/encoder.h"
#include "drivetrain/pid.h"

/// Time between PID steps in ms (20 ms = 50 Hz).
static const unsigned long CONTROL_MS = 20;

/// Target speed per wheel in counts/s {LEFT, RIGHT}.
static float target[2] = {0, 0};
/// millis() of the last PID step.
static unsigned long lastControl = 0;

void diffDriveSetup() {
  hbridgeSetup();
  encoderSetup();
}

void diffDriveSet(float speed, float turn) {
  target[LEFT]  = speed - turn;
  target[RIGHT] = speed + turn;
}

void diffDriveStop() {
  diffDriveSet(0, 0);
}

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
