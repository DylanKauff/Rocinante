// Lab 4.2.3 demo: drive the robot over WiFi, 3 laps around the center obstacle.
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
