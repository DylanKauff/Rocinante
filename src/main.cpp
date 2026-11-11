// Rocinante — Lab 4.2 mobile base -> SportsBall final project
// Flow: web.cpp or auto.cpp  ->  drive.cpp  ->  pid + encoder  ->  motor
// TODO:
//  - For 4.2.2 testing: temporarily call driveSet(<test speed>, 0) in setup().
//  - Keep loop() free of delay(); every module times itself with millis().

#include <Arduino.h>
#include "motion/drive.h"
#include "web.h"
#include "auto.h"
#include "beacon.h"

void setup() {
  Serial.begin(115200);
  driveSetup();
  webSetup();
  beaconSetup();
}

void loop() {
  webUpdate();                      // manual commands -> driveSet()
  if (autoRunning()) autoUpdate();  // autonomous commands -> driveSet()
  beaconUpdate();                   // classify IR frequency
  driveUpdate();                    // PID -> motors
}
