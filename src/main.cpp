// Rocinante — Lab 4.2 mobile base -> SportsBall final project
// Flow: web.cpp or autonomous.cpp  ->  diff_drive.cpp  ->  pid + encoder  ->  motor
// TODO:
//  - For 4.2.2 testing: temporarily call diffDriveSet(<test speed>, 0) in setup().
//  - Keep loop() free of delay(); every module times itself with millis().

#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "comms/web.h"
#include "behaviors/autonomous.h"
#include "sensors/beacon.h"

void setup() {
  Serial.begin(115200);
  diffDriveSetup();
  webSetup();
  beaconSetup();
}

void loop() {
  webUpdate();                      // manual commands -> diffDriveSet()
  if (autonomousRunning()) autonomousUpdate();  // autonomous commands -> diffDriveSet()
  beaconUpdate();                   // classify IR frequency
  diffDriveUpdate();                    // PID -> motors
}
