#include <Arduino.h>
#include "go_to.h"

void GoTo::start(float x, float y) {
  targetX = x;
  targetY = y;
  on = true;
  aiming = true;   // always aim first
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

  float errDeg = degrees(error);

  // switch steps: aimed well enough -> drive; knocked far off while driving -> aim again
  if (aiming && fabs(errDeg) < aimDeg) aiming = false;
  // (never re-aim within slowMm: up close a few mm of Vive noise swings the direction a lot -> twitching)
  else if (!aiming && fabs(errDeg) > 2 * aimDeg && dist > slowMm) aiming = true;

  float v, turn;
  if (aiming) {
    v = 0;                                          // 1. AIM: stand still,
    turn = errDeg > 0 ? maxTurn : -maxTurn;         //    turn hard toward the target
  } else {
    v = speed * min(1.0f, dist / slowMm);           // 2. DRIVE: straight at it, slowing near the end,
    turn = constrain(turnGain * errDeg, -maxTurn, maxTurn);   // small corrections only
  }
  // turnSign: if the Vive's axes are mirrored, a left turn makes theta go down, so steer the other way
  turn *= pose.turnSign;
  drive.set(v, turn);

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("goto  %s  dist %4.0f mm  error %+4.0f deg  speed %4.0f  turn %+4.0f\n",
                  aiming ? "AIM  " : "DRIVE", dist, errDeg, v, turn);
  }
}
