// Lab 4.2 EC3 demo: 3 s after power-on, find the beacon and turn the robot to face it.

#include <Arduino.h>
#include "sensors/beacon.h"
#include "sensors/ir_pan_servo.h"
#include "drivetrain/diff_drive.h"
#include "behaviors/face_beacon.h"

/// Wait this long after power-on before starting (time to set it down and step back).
static const unsigned long START_DELAY_MS = 3000;
/// true once the face-beacon behavior has been started.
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
