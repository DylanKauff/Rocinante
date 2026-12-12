#include <Arduino.h>
#include "go_to.h"

void GoTo::start(float x, float y, float arrive, bool avoid, float speedScale) {
  speedNow = speed * speedScale;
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

  // ---- the line: from where this trip started to the target ----
  float vpm = pose.vivePerMm;
  float lx = targetX - startX, ly = targetY - startY;
  float len = hypot(lx, ly);
  float ux = len > 1 ? lx / len : 1, uy = len > 1 ? ly / len : 0;   // unit direction along the line
  float along = (pose.x - startX) * ux + (pose.y - startY) * uy;    // how far along the line (Vive units)
  float side  = (pose.x - startX) * uy - (pose.y - startY) * ux;    // how far off it (Vive units, + = right)
  float leftMm = (len - along) / vpm;                                // still to go, along the line (mm)

  float dist = distanceMm();
  if (dist < arriveNow || leftMm < arriveNow) {   // close, or reached the end of the line (even if a bit to the side)
    stop();
    Serial.printf("goto  ARRIVED at x %.0f y %.0f (%.0f mm off the target, %.0f mm off the line)\n", pose.x, pose.y,
                  dist, side / vpm);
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

  // aim at a point ON THE LINE, lookaheadMm ahead of where we are along it (not at the target itself):
  // on the line -> points along the line.  Off to the side -> angles back toward the line, gently.
  // The aim point is always lookaheadMm ahead, so it never swings around near the end (no circling).
  float aheadX = startX + ux * (along + lookaheadMm * vpm);
  float aheadY = startY + uy * (along + lookaheadMm * vpm);
  float aim = atan2(aheadY - pose.y, aheadX - pose.x);
  // heading error: + = need to turn left (radians, -pi..pi)
  float error = atan2(sin(aim - pose.theta), cos(aim - pose.theta));

  float errDeg = degrees(error);

  // AIM only once, at the start: within aimDeg -> drive, and never turn in place again this trip
  if (aiming && fabs(errDeg) < aimDeg) aiming = false;

  // ---- obstacle ahead while driving? go around it ----
  if (!aiming && avoidNow && obstacleMm > 0 && leftMm > obstacleMm + 150 && tof.fresh() && tof.front != 0 &&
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
    v = speedNow;                                   // 2. DRIVE: along the line at this trip's speed (no slowing),
    turn = constrain(turnGain * errDeg, -maxTurn, maxTurn);   // small corrections only
  }
  // turnSign: if the Vive's axes are mirrored, a left turn makes theta go down, so steer the other way
  turn *= pose.turnSign;
  drive.set(v, turn);

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("goto  %s  to go %4.0f mm  off line %+4.0f mm  error %+4.0f deg  speed %4.0f  turn %+4.0f\n",
                  aiming ? "AIM  " : "DRIVE", leftMm, side / vpm, errDeg, v, turn);
  }
}
