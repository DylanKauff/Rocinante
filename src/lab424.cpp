// Lab 4.2.4 demo: detect the beacon (25 / 662 Hz); shown on Serial and the web page.

#include <Arduino.h>
#include "sensors/beacon.h"
#include "comms/web.h"
#include "drivetrain/diff_drive.h"

/// millis() of the last Serial print.
static unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  // diffDriveSetup();   // the web page drives through diff_drive, so set it up
  // webSetup();
  beaconSetup();
}

void loop() {
  // webUpdate();
  beaconUpdate();
  // diffDriveUpdate();

  if (millis() - lastPrint >= 250) {   // print 4x per second
    lastPrint = millis();
    // pin = raw level on the IR pin (GPIO 19) right now: should flicker 0/1 when the beacon is seen
    Serial.printf("beacon: %d Hz | pin %d\n", beaconFrequency(), digitalRead(19));
  }
}
