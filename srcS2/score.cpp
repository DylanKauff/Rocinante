#include <Arduino.h>
#include "score.h"

static float wrapAngle(float a) { return atan2(sin(a), cos(a)); }   // -pi..pi

const char* Score::stepName() {
  switch (step) {
    case LINE_UP:  return "lining up";
    case START:    return "moving to start";
    case SQUARE:   return "squaring up";
    case ARM_MOVE: return "arm moving";
    case DRIVE_IN: return "driving in";
    case RELEASE:  return "releasing";
    case BACK_OUT: return "backing out";
    default:       return "idle";
  }
}

void Score::goToStep(ScoreStep s) {
  step = s;
  stepStart = millis();
  armArrived = 0;
  message = String(goalName) + ": " + stepName();
  Serial.printf("score  %s\n", message.c_str());
}

bool Score::start(GoalType type) {
  if (!pose.valid) {
    message = "no Vive fix yet";
    return false;
  }
  goal = type;

  // the nearest goal of this type (red or blue end)
  MapLine red  = type == LOW_GOAL ? field.redLow : field.redHigh;
  MapLine blue = type == LOW_GOAL ? field.blueLow : field.blueHigh;
  float rx = (red.a.x + red.b.x) / 2, ry = (red.a.y + red.b.y) / 2;
  float bx = (blue.a.x + blue.b.x) / 2, by = (blue.a.y + blue.b.y) / 2;
  bool useRed = hypot(rx - pose.x, ry - pose.y) <= hypot(bx - pose.x, by - pose.y);
  MapLine g = useRed ? red : blue;
  gx = useRed ? rx : bx;
  gy = useRed ? ry : by;
  goalName = type == LOW_GOAL ? (useRed ? "red low goal" : "blue low goal") : (useRed ? "red high goal" : "blue high goal");

  // "out" = square to the goal line, pointing into the field (toward the middle of the 4 Marks)
  float cx = (field.redBottom.x + field.blueBottom.x + field.blueTop.x + field.redTop.x) / 4;
  float cy = (field.redBottom.y + field.blueBottom.y + field.blueTop.y + field.redTop.y) / 4;
  float lx = g.b.x - g.a.x, ly = g.b.y - g.a.y, len = hypot(lx, ly);
  nx = -ly / len;
  ny = lx / len;
  if (nx * (cx - gx) + ny * (cy - gy) < 0) { nx = -nx; ny = -ny; }   // flip to point into the field
  faceAngle = atan2(-ny, -nx);                                        // facing the goal = against "out"

  arm.moveTo(ARM_UP);   // up while driving
  goTo.start(gx + nx * lineUpMm * vpm(), gy + ny * lineUpMm * vpm());
  goToStep(LINE_UP);
  return true;
}

void Score::stop() {
  if (step == SCORE_IDLE) return;
  step = SCORE_IDLE;
  goTo.stop();   // also stops the robot
  message = String(goalName) + ": stopped";
}

void Score::update() {
  if (step == SCORE_IDLE) return;
  unsigned long inStep = millis() - stepStart;
  float headingErr = wrapAngle(faceAngle - pose.theta);   // + = goal direction is to the left
  float holdTurn = pose.turnSign * constrain(holdGain * degrees(headingErr), -alignTurn, alignTurn);

  switch (step) {
    case LINE_UP:   // Go-to drives; when it arrives, head for the start point on the same line
    case START:
      if (inStep > stepMs) {
        stop();
        message = String(goalName) + ": gave up (" + stepName() + " took too long)";
        Serial.printf("score  %s\n", message.c_str());
        return;
      }
      if (goTo.running()) return;
      if (step == LINE_UP) {
        goTo.start(gx + nx * startMm * vpm(), gy + ny * startMm * vpm());
        goToStep(START);
      } else {
        goToStep(SQUARE);
      }
      return;

    case SQUARE:   // small turn to face the goal straight on
      if (fabs(degrees(headingErr)) < alignDeg || inStep > squareMs) {
        drive.stop();
        arm.moveTo(goal == LOW_GOAL ? ARM_SCORE : ARM_DOWN);   // set the arm BEFORE driving in
        goToStep(ARM_MOVE);
        return;
      }
      drive.set(0, holdTurn);
      return;

    case ARM_MOVE:   // robot still: wait for the arm to get there + a moment to settle, then drive in
      if (arm.servo.angle == arm.targetDeg() && armArrived == 0) armArrived = millis();
      if (armArrived && millis() - armArrived >= settleMs) goToStep(DRIVE_IN);
      return;

    case DRIVE_IN: {   // straight forward, holding the heading, until close enough (or pushed against it)
      float outMm = ((pose.x - gx) * nx + (pose.y - gy) * ny) / vpm();   // robot center's distance out from the goal
      float contactMm = goal == LOW_GOAL ? lowContactMm : highContactMm;
      if (outMm <= contactMm || inStep > driveInMs) {
        drive.stop();
        if (goal == LOW_GOAL) claw.openHalf();   // half: a full open can catch on the low goal
        else claw.setClosed(false);
        goToStep(RELEASE);
        return;
      }
      drive.set(driveSpeed, holdTurn);
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        Serial.printf("score  driving in: %.0f mm out (stop at %.0f), heading off %+.0f deg\n", outMm, contactMm,
                      degrees(headingErr));
      }
      return;
    }

    case RELEASE:   // let the cube drop
      if (inStep >= settleMs) {
        backX = pose.x;
        backY = pose.y;
        goToStep(BACK_OUT);
      }
      return;

    case BACK_OUT: {   // straight back, then arm up: done
      float backed = hypot(pose.x - backX, pose.y - backY) / vpm();
      if (backed >= backMm || inStep > 3000) {
        drive.stop();
        arm.moveTo(ARM_UP);
        step = SCORE_IDLE;
        message = String(goalName) + ": DONE";
        Serial.printf("score  %s\n", message.c_str());
        return;
      }
      drive.set(-backSpeed, 0);
      return;
    }

    default:
      return;
  }
}
