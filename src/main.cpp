// Full robot program: web or autonomous commands -> diff drive -> PID -> motors.

#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "comms/web.h"
#include "comms/tophat.h"
#include "behaviors/autonomous.h"
#include "sensors/beacon.h"

void setup() {
  Serial.begin(115200);
  diffDriveSetup();
  webSetup();
  tophatSetup();
  beaconSetup();
}

void loop() {
  webUpdate();                                  // manual commands -> diffDriveSet()
  if (autonomousRunning()) autonomousUpdate();  // autonomous commands -> diffDriveSet()
  beaconUpdate();                               // classify IR frequency
  tophatUpdate();                               // 2 Hz: report packets, read health

  // dead (health 0) -> not allowed to move: cancel autonomous + override any command above
  if (!tophatAlive()) {
    if (autonomousRunning()) autonomousStop();
    diffDriveStop();
  }

  diffDriveUpdate();                            // PID -> motors
}
