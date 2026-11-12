#include <Arduino.h>
#include "drivetrain/encoder.h"
#include "drivetrain/hbridge.h"

static const int PIN_ENC[2] = {0, 1};     // {LEFT, RIGHT} (see docs/hardware.md)
static volatile long count[2] = {0, 0};   // volatile: changed inside ISR

// --- ISRs: one per wheel, tiny, runs on every pulse ---
static void IRAM_ATTR leftISR() {
  count[LEFT] += hbridgeDirection(LEFT);
}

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

// memory between calls (one per wheel)
static long lastCount[2] = {0, 0};
static unsigned long lastTime[2] = {0, 0};

float encoderSpeed(Wheel w) {
  long nowCount = count[w];                 // the current total count for this wheel
  unsigned long nowTime = micros();

  long dCount = nowCount -  lastCount[w];                   // how much the count changed
  float dt = (nowTime - lastTime[w]) / 1e6;   // time passed, in SECONDS

  // remember for next time
  lastCount[w] = nowCount;
  lastTime[w] = nowTime;

  if (dt <= 0) return 0;               // safety: never divide by zero
  return dCount / dt;                          // counts per second
}
