// Lab 4.2.3 demo: drive the robot over WiFi, 3 laps around the center obstacle.
// Uses drive (motor + encoder + PID) and web (WiFi page). Built by the "lab423" env.
// TODO:
//  - setup(): start Serial, then the drive and web modules.
//  - loop(): let the web page handle requests, then let drive run its PID step.
//  - No delay(): both modules time themselves.

#include <Arduino.h>
#include "../motion/drive.h"
#include "../web.h"

void setup() {
  Serial.begin(115200);
  driveSetup();
  webSetup();
}

void loop() {
  webUpdate();
  driveUpdate();
}
