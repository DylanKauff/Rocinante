#include <Arduino.h>
#include "claw.h"

void Claw::begin() {
  setClosed(false);
}

void Claw::setClosed(bool close) {
  closed = close;
  left.setAngle(close ? leftClosedDeg : leftOpenDeg);
  right.setAngle(close ? rightClosedDeg : rightOpenDeg);
}
