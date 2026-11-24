// Lab 4.2.2 demo: both wheels hold TARGET_SPEED with PID; prints target/speed/power for tuning.

#include <Arduino.h>
#include "drivetrain/hbridge.h"
#include "drivetrain/encoder.h"
#include "drivetrain/pid.h"

/// Speed both wheels try to hold, in counts/s. Pick a slow speed at lab.
static const float TARGET_SPEED_PCT = 0.5;
static const float TARGET_SPEED     = TARGET_SPEED_PCT * 2700;  // 2700 is max speed on 12V (black motors)
/// Time between control steps in ms.
static const unsigned long CONTROL_MS = 20;

/// millis() of the last control step.
static unsigned long lastControl = 0;

void setup() {
  Serial.begin(115200);   // must match monitor_speed in platformio.ini
  hbridgeSetup();
  encoderSetup();
}

void loop() {
  unsigned long now = millis();

  if (now - lastControl >= CONTROL_MS) {
    float dt = (now - lastControl) / 1e3;   // ms -> seconds
    lastControl = now;

    for (int i = 0; i < 2; i++) {
      Wheel w = (Wheel)i;
      float speed = encoderSpeed(w);
      float power = pidUpdate(w, TARGET_SPEED, speed, dt);
      hbridgeSet(w, power);

      if (i == 0) {
        Serial.printf("wheel %d  target %.0f  speed %.0f  power %.2f\n",
                      i, TARGET_SPEED, speed, power);
      }
    }
  }
}
