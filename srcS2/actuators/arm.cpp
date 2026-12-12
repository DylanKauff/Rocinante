#include <Arduino.h>
#include "arm.h"

void Arm::begin() {
  position = ARM_UP;
  pos = upDeg;
  servo.setAngle(upDeg);   // power-up: we don't know where it was, so go straight up (stowed)
  lastUpdate = millis();
}

void Arm::moveTo(ArmPosition where) {
  position = where;
}

int Arm::targetDeg() {
  if (position == ARM_SCORE) return scoreDeg;
  if (position == ARM_DOWN) return downDeg;
  return upDeg;
}

const char* Arm::name() {
  if (position == ARM_SCORE) return "score";
  if (position == ARM_DOWN) return "down";
  return "up";
}

void Arm::update() {
  unsigned long now = millis();
  if (now - lastUpdate < 20) return;
  float step = degPerS * (now - lastUpdate) / 1000.0;
  lastUpdate = now;

  float target = targetDeg();
  if (fabs(target - pos) <= step) pos = target;   // arrived
  else pos += (target > pos) ? step : -step;      // one step closer
  if ((int)pos != servo.angle) servo.setAngle((int)pos);
}
