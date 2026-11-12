#include <Arduino.h>
#include "drivetrain/hbridge.h"

// pins: {LEFT, RIGHT}
static const int PIN_EN[2]  = {-1, -1};   // PWM (H-bridge enable)
static const int PIN_IN1[2] = {-1, -1};   // direction A
static const int PIN_IN2[2] = {-1, -1};   // direction B

static const int PWM_FREQ = 1000;          // Hz
static const int PWM_BITS = 10;            // duty range 0..1023

static int lastDir[2] = {1, 1};

void hbridgeSetup() {
  for (int i = 0; i < 2; i++){
    pinMode(PIN_IN1[i], OUTPUT);
    pinMode(PIN_IN2[i], OUTPUT);
    ledcAttach(PIN_EN[i], PWM_FREQ, PWM_BITS);
  }
}

void hbridgeSet(Wheel w, float power) {
  power = constrain(power, -1, 1);

  if (power > 0){
    digitalWrite(PIN_IN1[w], HIGH);
    digitalWrite(PIN_IN2[w], LOW);
    lastDir[w] = 1;
  } else if (power < 0) {
    digitalWrite(PIN_IN1[w], LOW);
    digitalWrite(PIN_IN2[w], HIGH);
    lastDir[w] = -1;
  } else {
    digitalWrite(PIN_IN1[w], LOW);
    digitalWrite(PIN_IN2[w], LOW);
  }

  int duty = fabs(power) * 1023;

  ledcWrite(PIN_EN[w], duty);
}

int hbridgeDirection(Wheel w) {
  return lastDir[w];
}
