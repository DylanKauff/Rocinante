// Lab 4.2.2 demo: closed-loop wheel speed control.
//   Part A: wheel off the ground holds a slow constant speed; grab it -> PWM goes up.
//   Part B: both wheels under speed control -> robot drives straight.
// Uses only motor / encoder / pid. Built by the "lab422" env (see platformio.ini).

#include <Arduino.h>
#include "../motion/motor.h"
#include "../motion/encoder.h"
#include "../motion/pid.h"

static const float TARGET_SPEED = 0;          // counts/s — pick a slow speed at lab
static const unsigned long CONTROL_MS = 20;   // control loop period

static unsigned long lastControl = 0;

void setup() {
  Serial.begin(___);           // must match monitor_speed in platformio.ini
  motorSetup();
  ___;                         // what else needs setting up?
}

void loop() {
  unsigned long now = millis();

  if (now - lastControl >= ___) {
    float dt = (now - lastControl) / ___;     // ms -> seconds (remember the decimal!)
    lastControl = ___;

    for (int i = 0; i < 2; i++) {
      Wheel w = (Wheel)i;
      float speed = ___;
      float power = ___;
      ___;                                     // send the power to the motor

      Serial.printf("wheel %d  target %.0f  speed %.0f  power %.2f\n",
                    i, TARGET_SPEED, speed, power);
    }
  }
}
