// SN754410 H-bridge, 2 pins per motor: PWM on IN1 = forward, PWM on IN2 = reverse (EN tied to 5 V).
// Wheel spins the wrong way? Swap its IN1/IN2 numbers below.
// Old 3-pin (EN) version: git checkout hbridge-3pin -- src/drivetrain/hbridge.cpp

#include <Arduino.h>
#include "drivetrain/hbridge.h"

/// Forward pin for each motor {LEFT, RIGHT} (SN754410 pin 2 / pin 10).
static const int PIN_IN1[2] = {25, 32};
/// Reverse pin for each motor {LEFT, RIGHT} (SN754410 pin 7 / pin 15).
static const int PIN_IN2[2] = {26, 33};

/// PWM frequency in Hz.
static const int PWM_FREQ = 1000;
/// PWM resolution in bits (10 bits -> duty 0..1023).
static const int PWM_BITS = 10;
/// Largest duty value (100% on) for PWM_BITS.
static const int MAX_DUTY = 1023;

/// Last commanded direction per motor: +1 forward, -1 reverse (encoders use this).
static int lastDir[2] = {1, 1};

void hbridgeSetup() {
  for (int i = 0; i < 2; i++) {
    ledcAttach(PIN_IN1[i], PWM_FREQ, PWM_BITS);   // both pins carry PWM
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
