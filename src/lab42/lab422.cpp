#include <Arduino.h>
#include "../drivetrain/hbridge.h"
#include "../drivetrain/encoder.h"
#include "../drivetrain/pid.h"

static const float TARGET_SPEED = 0;          // counts/s — pick a slow speed at lab
static const unsigned long CONTROL_MS = 20;   // control loop period

static unsigned long lastControl = 0;

void setup() {
  Serial.begin(115200); // must match monitor_speed in platformio.ini
  hbridgeSetup();
  encoderSetup();
}

void loop() {
  unsigned long now = millis();

  if (now - lastControl >= CONTROL_MS) {
    float dt = (now - lastControl) / 1e3; // ms -> seconds
    lastControl = now;

    for (int i = 0; i < 2; i++) {
      Wheel w = (Wheel)i;
      float speed = encoderSpeed(w);
      float power = pidUpdate(w, TARGET_SPEED, speed, dt);
      hbridgeSet(w, power); // send the power to the motor

      Serial.printf("wheel %d  target %.0f  speed %.0f  power %.2f\n",
                    i, TARGET_SPEED, speed, power);
    }
  }
}
