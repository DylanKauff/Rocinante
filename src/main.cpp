// Clank-Spank — Lab 4.2 mobile base
// TODO:
//  - setup(): Serial.begin(115200), then call each module's setup.
//  - loop(): web commands -> wheel targets -> PID every ~20 ms -> beacon update.
//  - No delay() in loop(); time things with millis().

#include <Arduino.h>
#include "motor.h"
#include "encoder.h"
#include "pid.h"
#include "web.h"
#include "beacon.h"

void setup() {
  Serial.begin(115200);
  motorSetup();
  encoderSetup();
  webSetup();
  beaconSetup();
}

void loop() {
  webUpdate();      // handle page requests
  beaconUpdate();   // classify IR frequency

  // TODO: every ~20 ms:
  //   speed = encoderSpeed(wheel)
  //   power = pidUpdate(wheel, webTargetSpeed(wheel), speed, dt)
  //   motorSet(wheel, power)
}
