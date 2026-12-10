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

void Claw::openHalf() {
  closed = false;
  left.setAngle((leftClosedDeg + leftOpenDeg) / 2);
  right.setAngle((rightClosedDeg + rightOpenDeg) / 2);
}
