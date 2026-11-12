// Lab 4.2.4 demo: detect the beacon frequency (25 Hz vs 662 Hz).
// Shows it on the Serial monitor and on the web page ("Read beacon" button).
// Built by the "lab424" env.

#include <Arduino.h>
#include "sensors/beacon.h"
#include "comms/web.h"
#include "drivetrain/diff_drive.h"

static unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  diffDriveSetup();     // web.cpp drives through drive, so it must be set up
  webSetup();
  beaconSetup();
}

void loop() {
  webUpdate();
  beaconUpdate();
  diffDriveUpdate();

  if (millis() - lastPrint >= 250) {   // print 4x per second
    lastPrint = millis();
    Serial.printf("beacon: %d Hz\n", beaconFrequency());
  }
}
