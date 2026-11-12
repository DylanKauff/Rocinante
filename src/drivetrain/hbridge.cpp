// SN754410 H-bridge, 2 pins per motor (see docs/hardware.md).
// EN is tied to 5 V on the board (always enabled). Speed + direction both come from IN1/IN2:
//   forward: PWM on IN1, IN2 = 0      reverse: IN1 = 0, PWM on IN2      stop: both 0
// If a wheel spins the wrong way, swap its IN1/IN2 numbers below (no rewiring needed).

#include <Arduino.h>
#include "drivetrain/hbridge.h"

// pins: {LEFT, RIGHT}
static const int PIN_IN1[2] = {6, 18};    // SN754410 pin 2 (1A) / pin 10 (3A)
static const int PIN_IN2[2] = {7, 19};    // SN754410 pin 7 (2A) / pin 15 (4A)

static const int PWM_FREQ = 1000;          // Hz
static const int PWM_BITS = 10;            // duty range 0..1023
static const int MAX_DUTY = 1023;

static int lastDir[2] = {1, 1};

void hbridgeSetup() {
  for (int i = 0; i < 2; i++) {
    ledcAttach(PIN_IN1[i], PWM_FREQ, PWM_BITS);   // both pins carry PWM now
    ledcAttach(PIN_IN2[i], PWM_FREQ, PWM_BITS);
    ledcWrite(PIN_IN1[i], 0);                     // start stopped
    ledcWrite(PIN_IN2[i], 0);
  }
}

void hbridgeSet(Wheel w, float power) {
  power = constrain(power, -1, 1);
  int duty = fabs(power) * MAX_DUTY;

  if (power > 0) {              // forward: PWM on IN1
    ledcWrite(PIN_IN1[w], duty);
    ledcWrite(PIN_IN2[w], 0);
    lastDir[w] = 1;
  } else if (power < 0) {       // reverse: PWM on IN2
    ledcWrite(PIN_IN1[w], 0);
    ledcWrite(PIN_IN2[w], duty);
    lastDir[w] = -1;
  } else {                      // stop: both low
    ledcWrite(PIN_IN1[w], 0);
    ledcWrite(PIN_IN2[w], 0);
  }
}

int hbridgeDirection(Wheel w) {
  return lastDir[w];
}
