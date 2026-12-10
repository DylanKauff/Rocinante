#include <Arduino.h>
#include "go_to.h"

void GoTo::start(float x, float y, float arrive, bool avoid) {
  arriveNow = arrive > 0 ? arrive : arriveMm;
  avoidNow = avoid;
  targetX = x;
  targetY = y;
  startX = pose.x;   // the line runs from here to the target
  startY = pose.y;
  on = true;
  aiming = true;     // always aim first
  following = false;
  Serial.printf("goto  target x %.0f y %.0f%s\n", x, y, avoid ? "" : "  (no obstacle check)");
}

void GoTo::stop() {
  on = false;
  following = false;
  drive.stop();
}

float GoTo::distanceMm() {
  return hypot(targetX - pose.x, targetY - pose.y) / pose.vivePerMm;
}

float GoTo::offLineMm() {
  float lx = targetX - startX, ly = targetY - startY;
  float len = hypot(lx, ly);
  if (len < 1) return 0;
  // sideways distance from the line = cross product / line length
  return fabs(lx * (pose.y - startY) - ly * (pose.x - startX)) / len / pose.vivePerMm;
}

void GoTo::update() {
  if (!on) return;

  if (!pose.valid) {   // no Vive fix yet: don't know where we are
    drive.stop();
    return;
  }

  float dist = distanceMm();
  if (dist < arriveNow) {
    stop();
    Serial.printf("goto  ARRIVED at x %.0f y %.0f (%.0f mm off)\n", pose.x, pose.y, dist);
    return;
  }

  // ---- walking around an obstacle (Bug 2) ----
  if (following) {
    float moved = hypot(pose.x - hitX, pose.y - hitY) / pose.vivePerMm;
    if (offLineMm() < leaveLineMm && dist < hitDistMm - leaveCloserMm && moved > leaveCloserMm) {
      following = false;   // back on the line, and closer than where we hit: head for the target again
      aiming = true;
      Serial.println("goto  around the obstacle: back on the line, heading for the target");
    } else if (millis() - followStart > followMs) {
      stop();
      Serial.println("goto  GAVE UP: couldn't get around the obstacle");
      return;
    } else {
      wall.step();   // keep the obstacle on the right
      return;
    }
  }

  // heading error: + = target is to the left (radians, -pi..pi)
  float aim = atan2(targetY - pose.y, targetX - pose.x);
  float error = atan2(sin(aim - pose.theta), cos(aim - pose.theta));

  float errDeg = degrees(error);

  // switch steps: aimed well enough -> drive; knocked far off while driving -> aim again
  if (aiming && fabs(errDeg) < aimDeg) aiming = false;
  // (never re-aim within slowMm: up close a few mm of Vive noise swings the direction a lot -> twitching)
  else if (!aiming && fabs(errDeg) > 2 * aimDeg && dist > slowMm) aiming = true;

  // ---- obstacle ahead while driving? go around it ----
  if (!aiming && avoidNow && obstacleMm > 0 && dist > obstacleMm + 150 && tof.fresh() && tof.front != 0 &&
      tof.front < obstacleMm) {
    following = true;
    hitX = pose.x;
    hitY = pose.y;
    hitDistMm = dist;
    followStart = millis();
    Serial.printf("goto  OBSTACLE %u mm ahead: going around it (keeping it on the right)\n", tof.front);
    wall.step();
    return;
  }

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
