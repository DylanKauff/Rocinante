// Full robot program: web commands -> diff drive -> PID -> motors, plus Top Hat, Vive, and IR sweep.
// (Autonomous is commented out for now: manual driving only.)
// The web server runs by itself on core 0; everything below runs on core 1.

#include <Arduino.h>
#include "drivetrain/diff_drive.h"
#include "comms/web.h"
#include "comms/tophat.h"
// #include "behaviors/autonomous.h"   // autonomous off for now
#include "behaviors/ir_sweep.h"
#include "sensors/beacon.h"
#include "sensors/vive.h"
#include "sensors/ir_pan.h"

void setup() {
  Serial.begin(115200);
  diffDriveSetup();
  webSetup();
  tophatSetup();
  beaconSetup();
  viveSetup();
  irPanSetup();
  irSweepSetup();   // servo starts all the way left
}

void loop() {
  webUpdate();  // apply phone commands -> diffDriveSet(), servo switch
  //  if (autonomousRunning()) autonomousUpdate();  // autonomous off for now
  beaconUpdate();                               // classify IR frequency
  viveUpdate();                                 // position on the field
  irSweepUpdate();                              // IR servo swings 180 deg back and forth (only while the web button is ON)
  tophatUpdate();                               // 2 Hz: report packets, read health

  // dead (health 0) -> not allowed to move: override any command above
  if (!tophatAlive()) {
    // if (autonomousRunning()) autonomousStop();   // autonomous off for now
    diffDriveStop();
  }

  diffDriveUpdate();                            // PID -> motors
}
