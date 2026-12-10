#include <Arduino.h>
#include "score.h"

static float wrapAngle(float a) { return atan2(sin(a), cos(a)); }   // -pi..pi

const char* Score::stepName() {
  switch (step) {
    case START:    return "going to the low goal spot";
    case TO_RAMP:  return "going to the ramp";
    case CLIMB:    return "climbing the ramp";
    case SQUARE:   return afterSquare == CLIMB ? "facing up the ramp" : "squaring up";
    case SETTLE:   return "settling";
    case ARM_MOVE: return "arm moving";
    case DRIVE_IN: return goal == LOW_GOAL ? "driving in" : "creeping to the edge";
    case RELEASE:  return "releasing";
    case BACK_OUT: return "backing out";
    default:       return "idle";
  }
}

void Score::goToStep(ScoreStep s) {
  step = s;
  stepStart = millis();
  armArrived = 0;
  closeTof = false;
  message = String(goalName) + ": " + stepName();
  Serial.printf("score  %s\n", message.c_str());
}

void Score::squareTo(float angle, ScoreStep next) {
  faceAngle = angle;
  afterSquare = next;
  squareStart = millis();
  goToStep(SQUARE);
}

void Score::squared() {
  drive.stop();
  if (afterSquare == CLIMB) {
    goToStep(CLIMB);   // wall following up the ramp (update() does it)
  } else {
    arm.moveTo(goal == LOW_GOAL ? ARM_SCORE : ARM_DOWN);   // set the arm BEFORE driving in
    goToStep(ARM_MOVE);
  }
}

bool Score::start(GoalType type, bool red) {
  if (!pose.valid) {
    message = "no Vive fix yet";
    return false;
  }
  goal = type;

  // always our own team's color
  bool useRed = red;
  MapLine g = type == LOW_GOAL ? (useRed ? field.redLow : field.blueLow) : (useRed ? field.redHigh : field.blueHigh);
  gx = (g.a.x + g.b.x) / 2;
  gy = (g.a.y + g.b.y) / 2;
  goalName = type == LOW_GOAL ? (useRed ? "red low goal" : "blue low goal") : (useRed ? "red high goal" : "blue high goal");

  // n = square to the goal line, pointing out onto the floor (toward the middle of the 4 Marks)
  float cx = (field.redBottom.x + field.blueBottom.x + field.blueTop.x + field.redTop.x) / 4;
  float cy = (field.redBottom.y + field.blueBottom.y + field.blueTop.y + field.redTop.y) / 4;
  float lx = g.b.x - g.a.x, ly = g.b.y - g.a.y, len = hypot(lx, ly);
  nx = -ly / len;
  ny = lx / len;
  if (nx * (cx - gx) + ny * (cy - gy) < 0) { nx = -nx; ny = -ny; }   // flip to point onto the floor

  arm.moveTo(ARM_UP);   // up while driving

  if (type == LOW_GOAL) {
    MapPoint spot = useRed ? redLowSpot : blueLowSpot;
    goTo.start(spot.x, spot.y, startArriveMm);   // tight: lined up with the opening
    goToStep(START);
  } else {
    // ramp points in field mm (red side; blue is mirrored end to end), then to Vive units
    float L = field.lengthMm, W = field.widthMm;
    float edge = W - field.rampDepthMm;                       // v of the platform's floor-side edge
    float midV = W - field.rampDepthMm / 2;                    // middle of the ramp's width
    float rampEnd = field.rampStartMm + field.rampLengthMm;    // top of the ramp
    float uBottom = field.rampStartMm - rampBottomMm;          // floor, just before the ramp
    float uTop = rampEnd + field.highGoalOffsetMm + field.highGoalWidthMm / 2;   // beside the basket
    float vTop = min(midV, edge + platformInMm);
    if (!useRed) { uBottom = L - uBottom; uTop = L - uTop; }
    climbLeftWall = useRed;   // red climbs toward blue (+u): top wall on the left. Blue climbs the other way: right
    rampBottom = field.toVive(uBottom, midV);
    platformSpot = field.toVive(uTop, vTop);
    goTo.start(rampBottom.x, rampBottom.y);
    goToStep(TO_RAMP);
  }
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
  float headingErr = wrapAngle(faceAngle - pose.theta);   // + = target direction is to the left
  float holdTurn = pose.turnSign * constrain(holdGain * degrees(headingErr), -alignTurn, alignTurn);

  switch (step) {
    case CLIMB: {   // wall following up the ramp along the top wall, front ToF off
      // how far up: progress along the ramp's direction (foot -> platform spot), from the foot
      float dx = platformSpot.x - rampBottom.x, dy = platformSpot.y - rampBottom.y, len = hypot(dx, dy);
      float upMm = ((pose.x - rampBottom.x) * dx + (pose.y - rampBottom.y) * dy) / len / vpm();
      float toGoMm = len / vpm() - upMm;
      if (toGoMm <= 0) {   // beside the basket: face the platform edge
        drive.stop();
        squareTo(atan2(ny, nx), ARM_MOVE);
        return;
      }
      if (inStep > stepMs) {
        stop();
        message = String(goalName) + ": gave up (climbing took too long)";
        Serial.printf("score  %s\n", message.c_str());
        return;
      }
      wall.step(climbLeftWall, false);
      if (millis() - lastPrint >= 500) {
        lastPrint = millis();
        Serial.printf("score  climbing: %.0f mm to go\n", toGoMm);
      }
      return;
    }

    case START:     // Go-to steps: wait for Go-to to arrive, then the next one
    case TO_RAMP:
      if (inStep > stepMs) {
        stop();
        message = String(goalName) + ": gave up (" + stepName() + " took too long)";
        Serial.printf("score  %s\n", message.c_str());
        return;
      }
      if (goTo.running()) return;
      if (step == START) {
        squareTo(atan2(-ny, -nx), ARM_MOVE);   // face the end wall square on (against "out")
      } else {   // TO_RAMP done: face up the ramp
        squareTo(atan2(platformSpot.y - rampBottom.y, platformSpot.x - rampBottom.x), CLIMB);
      }
      return;

    case SQUARE:   // turn in place to face faceAngle
      if (millis() - squareStart > squareMs) {   // taking too long: go anyway
        squared();
        return;
      }
      if (fabs(degrees(headingErr)) < alignDeg) {   // looks lined up: stop and let the heading settle
        drive.stop();
        goToStep(SETTLE);
        return;
      }
      drive.set(0, holdTurn);
      return;

    case SETTLE:   // stand still; turning in place makes the Vive heading lag, so check again after a pause
      if (inStep < pauseMs) return;
      if (fabs(degrees(headingErr)) < alignDeg || millis() - squareStart > squareMs) squared();
      else goToStep(SQUARE);   // drifted off once settled: square up again
      return;

    case ARM_MOVE:   // robot still: wait for the arm to get there + a moment to settle, then drive in
      if (arm.servo.angle == arm.targetDeg() && armArrived == 0) armArrived = millis();
      if (armArrived && millis() - armArrived >= settleMs) goToStep(DRIVE_IN);
      return;

    case DRIVE_IN: {   // straight forward, holding the heading, until close enough (or pushed against it)
      // robot center's distance from the goal line: low = out on the floor (+n), high = in on the platform (-n)
      float side = goal == LOW_GOAL ? 1 : -1;
      float outMm = side * ((pose.x - gx) * nx + (pose.y - gy) * ny) / vpm();
      float contactMm = goal == LOW_GOAL ? lowContactMm : highContactMm;
      float tofStopMm = goal == LOW_GOAL ? lowTofMm : highTofMm;
      // front ToF if it's set up and seeing something (accurate up close), else the Vive's distance
      bool useTof = tofStopMm > 0 && tof.fresh() && tof.front != 0;
      if (useTof && tof.front < 100) closeTof = true;   // the ToF has seen the wall up close this drive-in
      bool there;
      if (useTof) there = tof.front <= tofStopMm;
      else if (closeTof) there = true;   // ToF went to 0 right at the wall (too close to measure) = there
      else there = outMm <= contactMm;   // ToF never saw it: use the Vive
      if (there || inStep > driveInMs) {
        drive.stop();
        if (goal == LOW_GOAL) claw.openHalf();   // half: a full open can catch on the low goal
        else claw.setClosed(false);
        goToStep(RELEASE);
        return;
      }
      drive.set(driveSpeed, holdTurn);
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        if (useTof)
          Serial.printf("score  driving in: front ToF %u mm (stop at %.0f), heading off %+.0f deg\n", tof.front,
                        tofStopMm, degrees(headingErr));
        else
          Serial.printf("score  driving in: Vive %.0f mm from the goal (stop at %.0f), heading off %+.0f deg\n",
                        outMm, contactMm, degrees(headingErr));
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
