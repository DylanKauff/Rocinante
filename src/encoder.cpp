// Reads wheel speed from the photointerrupter encoders (no quadrature).
// TODO:
//  - attachInterrupt() on each pin; the ISR just adds motorDirection(w) to count[w].
//  - encoderSpeed(): (count change) / (time change) since the last call.
//  - Print counts to Serial to check direction + counting before using PID.

#include <Arduino.h>
#include "encoder.h"

static const int PIN_ENC[2] = {-1, -1};   // {LEFT, RIGHT}

static volatile long count[2] = {0, 0};   // volatile: changed inside ISR

void encoderSetup() {
  // TODO
}

long encoderCount(Wheel w) {
  return count[w];
}

float encoderSpeed(Wheel w) {
  // TODO
  return 0;
}
