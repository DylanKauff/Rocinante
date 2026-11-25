// Wheel encoders: hardware counts every pulse; direction comes from the last motor command. No interrupts.

#include <Arduino.h>
#include "drivetrain/encoder.h"
#include "drivetrain/hbridge.h"
#include "sensors/edge_counter.h"

/// Encoder signal pin per wheel {LEFT, RIGHT}.
static const int PIN_ENC[2] = {34, 35};
/// Hardware pulse counter per wheel.
static EdgeCounter counter[2];
/// Running pulse count per wheel (+ forward, - reverse).
static long count[2] = {0, 0};

/// Add the pulses the hardware counted since last time, signed by motor direction.
static void poll(Wheel w) {
  count[w] += counter[w].delta() * hbridgeDirection(w);
}

void encoderSetup() {
  counter[LEFT].begin(PIN_ENC[LEFT]);
  counter[RIGHT].begin(PIN_ENC[RIGHT]);
}

long encoderCount(Wheel w) {
  poll(w);
  return count[w];
}

/// Count at the previous encoderSpeed() call, per wheel.
static long lastCount[2] = {0, 0};
/// micros() at the previous encoderSpeed() call, per wheel.
static unsigned long lastTime[2] = {0, 0};

float encoderSpeed(Wheel w) {
  long nowCount = encoderCount(w);
  unsigned long nowTime = micros();

  long dCount = nowCount - lastCount[w];      // counts since last call
  float dt = (nowTime - lastTime[w]) / 1e6;   // seconds since last call

  // remember for next time
  lastCount[w] = nowCount;
  lastTime[w] = nowTime;

  if (dt <= 0) return 0;   // never divide by zero
  return dCount / dt;      // counts per second
}
