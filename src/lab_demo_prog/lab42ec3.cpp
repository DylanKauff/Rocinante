// Lab 4.2 EC3 demo: find the beacon with the servo-mounted IR sensor, turn the robot to face it.
// Waits 3 s after power-on (set it down, step back), then runs the face-beacon behavior.
// Built by the "lab42ec3" env.

#include <Arduino.h>
#include "sensors/beacon.h"
#include "sensors/ir_pan_servo.h"
#include "drivetrain/diff_drive.h"
#include "behaviors/face_beacon.h"

static const unsigned long START_DELAY_MS = 3000;
static bool started = false;

void setup() {
  Serial.begin(115200);
  diffDriveSetup();
  beaconSetup();
  irPanSetup();
}

void loop() {
  beaconUpdate();

  if (!started && millis() > START_DELAY_MS) {
    faceBeaconStart();
    started = true;
  }
  if (started) {
    bool done = faceBeaconUpdate();
    if (done) diffDriveStop();
  }

  diffDriveUpdate();
}
