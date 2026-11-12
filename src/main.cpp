// Full robot program: web or autonomous commands -> diff drive -> PID -> motors.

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
  webUpdate();                                  // manual commands -> diffDriveSet()
  if (autonomousRunning()) autonomousUpdate();  // autonomous commands -> diffDriveSet()
  beaconUpdate();                               // classify IR frequency
  diffDriveUpdate();                            // PID -> motors
}
