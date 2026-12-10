#include <Arduino.h>
#include "go_to.h"

void GoTo::start(float x, float y) {
  targetX = x;
  targetY = y;
  on = true;
  Serial.printf("goto  target x %.0f y %.0f\n", x, y);
}

void GoTo::stop() {
  on = false;
  drive.stop();
}

float GoTo::distanceMm() {
  return hypot(targetX - pose.x, targetY - pose.y) / pose.vivePerMm;
}

void GoTo::update() {
  if (!on) return;

  if (!pose.valid) {   // no Vive fix yet: don't know where we are
    drive.stop();
    return;
  }

  float dist = distanceMm();
  if (dist < arriveMm) {
    stop();
    Serial.printf("goto  ARRIVED at x %.0f y %.0f (%.0f mm off)\n", pose.x, pose.y, dist);
    return;
  }

  // heading error: + = target is to the left (radians, -pi..pi)
  float aim = atan2(targetY - pose.y, targetX - pose.x);
  float error = atan2(sin(aim - pose.theta), cos(aim - pose.theta));

  // turnSign: if the Vive's axes are mirrored, a left turn makes theta go down, so steer the other way
  float turn = pose.turnSign * constrain(turnGain * degrees(error), -maxTurn, maxTurn);
  float v = max(minSpeed, speed * cosf(error)) * min(1.0f, dist / slowMm);   // arc, don't spin (front wheels skid)
  drive.set(v, turn);

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("goto  dist %4.0f mm  error %+4.0f deg  speed %4.0f  turn %+4.0f\n", dist, degrees(error), v, turn);
  }
}
