// Lab 4.2.3 demo: drive the robot over WiFi, 3 laps around the center obstacle.
#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "comms/web.h"

void setup() {
  Serial.begin(115200);
  diffDriveSetup();
  webSetup();
}

void loop() {
  webUpdate();
  diffDriveUpdate();
}
