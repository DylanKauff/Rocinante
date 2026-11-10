// Drives the two wheels through the SN754410 H-bridge.
// TODO:
//  - Fill in pins below; set up PWM with ledcAttach(pin, freq, resolution).
//  - motorSet(): sign of power -> direction pins, |power| -> ledcWrite duty.
//  - Store the last direction in lastDir[] (encoder.cpp needs it).

#include <Arduino.h>
#include "motor.h"

// pins: {LEFT, RIGHT}
static const int PIN_EN[2]  = {-1, -1};   // PWM (H-bridge enable)
static const int PIN_IN1[2] = {-1, -1};   // direction A
static const int PIN_IN2[2] = {-1, -1};   // direction B

static const int PWM_FREQ = 1000;          // Hz
static const int PWM_BITS = 10;            // duty range 0..1023

static int lastDir[2] = {1, 1};

void motorSetup() {
  // TODO
}

void motorSet(Wheel w, float power) {
  // TODO
}

int motorDirection(Wheel w) {
  return lastDir[w];
}
