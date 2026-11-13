// Wheel encoders: an interrupt counts every pulse; direction comes from the last motor command.

#include <Arduino.h>
#include "drivetrain/encoder.h"
#include "drivetrain/hbridge.h"

/// Encoder signal pin per wheel {LEFT, RIGHT}.
static const int PIN_ENC[2] = {34, 35};
/// Running pulse count per wheel. volatile: changed inside the interrupts.
static volatile long count[2] = {0, 0};

/// Interrupt: left encoder pulse -> add +1 or -1 depending on motor direction.
static void IRAM_ATTR leftISR() {
  count[LEFT] += hbridgeDirection(LEFT);
}

/// Interrupt: right encoder pulse -> add +1 or -1 depending on motor direction.
static void IRAM_ATTR rightISR() {
  count[RIGHT] += hbridgeDirection(RIGHT);
}

void encoderSetup() {
  pinMode(PIN_ENC[LEFT], INPUT);
  pinMode(PIN_ENC[RIGHT], INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC[0]), leftISR, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC[1]), rightISR, RISING);
}

long encoderCount(Wheel w) {
  return count[w];
}

/// Count at the previous encoderSpeed() call, per wheel.
static long lastCount[2] = {0, 0};
/// micros() at the previous encoderSpeed() call, per wheel.
static unsigned long lastTime[2] = {0, 0};

float encoderSpeed(Wheel w) {
  long nowCount = count[w];
  unsigned long nowTime = micros();

  long dCount = nowCount - lastCount[w];       // counts since last call
  float dt = (nowTime - lastTime[w]) / 1e6;   // seconds since last call

  // remember for next time
  lastCount[w] = nowCount;
  lastTime[w] = nowTime;

  if (dt <= 0) return 0;   // never divide by zero
  return dCount / dt;      // counts per second
}
