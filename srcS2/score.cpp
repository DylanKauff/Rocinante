#include <Arduino.h>
#include "score.h"

const unsigned long STEP_MS = 15000;     // any step longer than this = give up
const unsigned long DRIVE_IN_MS = 3000;  // driving in longer than this = pushed against it = there
const unsigned long RELEASE_MS = 500;    // time for the cube to drop

static float wrapAngle(float a) { return atan2(sin(a), cos(a)); }   // -pi..pi

const char* Score::stepName() {
  switch (step) {
    case GO_A:     return "going to A";
    case GO_B:     return "going to B (lining up)";
    case GO_RAMP:  return "going to the ramp";
    case FACE:     return "turning to face";
    case CLIMB:    return "climbing the ramp";
    case ARM:      return "arm moving";
    case DRIVE_IN: return "driving in";
    case AT_WALL:  return "at the wall: arm to score";
    case RELEASE:  return "releasing";
    default:       return "idle";
  }
}

void Score::goToStep(ScoreStep s) {
  step = s;
  stepStart = millis();
  closeTof = false;
  message = String(goalName) + ": " + stepName();
  Serial.printf("score  %s\n", message.c_str());
}

void Score::face(float angle) {
  drive.stop();
  faceAngle = angle;
  goToStep(FACE);
}

bool Score::start(GoalType type, bool red) {
  if (!pose.valid) {
    message = "no Vive fix yet";
    return false;
  }
  goal = type;
  climbed = false;
  MapLine g = type == LOW_GOAL ? (red ? field.redLow : field.blueLow) : (red ? field.redHigh : field.blueHigh);
  gx = (g.a.x + g.b.x) / 2;
  gy = (g.a.y + g.b.y) / 2;
  goalName = type == LOW_GOAL ? (red ? "red low goal" : "blue low goal") : (red ? "red high goal" : "blue high goal");

  // n = square to the goal line (end wall / platform edge), pointing out onto the floor (toward the field's middle)
  float cx = (field.redBottom.x + field.blueBottom.x + field.blueTop.x + field.redTop.x) / 4;
  float cy = (field.redBottom.y + field.blueBottom.y + field.blueTop.y + field.redTop.y) / 4;
  float lx = g.b.x - g.a.x, ly = g.b.y - g.a.y, len = hypot(lx, ly);
  nx = -ly / len;
  ny = lx / len;
  if (nx * (cx - gx) + ny * (cy - gy) < 0) { nx = -nx; ny = -ny; }

  if (type == LOW_GOAL) {   // (for now: just A, B, then the wall. No arm, no claw)
    lowA = red ? redLowA : blueLowA;
    lowB = red ? redLowB : blueLowB;
    goTo.start(lowA.x, lowA.y);
    goToStep(GO_A);
  } else {
    // ramp points in field mm (red side; blue mirrored end to end) -> Vive units
    float L = field.lengthMm, W = field.widthMm;
    float edge = W - field.rampDepthMm;                       // v of the platform's floor-side edge
    float midV = W - field.rampDepthMm / 2;                    // middle of the ramp's width
    float rampEnd = field.rampStartMm + field.rampLengthMm;    // top of the ramp
    float uBottom = field.rampStartMm - rampBottomMm;
    float uTop = rampEnd + field.highGoalOffsetMm + field.highGoalWidthMm / 2;   // level with the basket
    if (!red) { uBottom = L - uBottom; uTop = L - uTop; }
    rampBottom = field.toVive(uBottom, midV);
    platformSpot = field.toVive(uTop, min(midV, edge + platformInMm));
    climbLeftWall = red;   // red climbs toward the blue end: top wall on the left. Blue: on the right
    arm.moveTo(ARM_UP);   // up while driving
    goTo.start(rampBottom.x, rampBottom.y);
    goToStep(GO_RAMP);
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
  if (inStep > STEP_MS) {
    stop();
    message = String(goalName) + ": gave up (" + stepName() + " took too long)";
    Serial.printf("score  %s\n", message.c_str());
    return;
  }
  float errDeg = degrees(wrapAngle(faceAngle - pose.theta));   // + = need to turn left

  switch (step) {
    case GO_A:      // Go-to A; when it arrives, Go-to B (that trip's line runs A -> B, straight at the goal)
      if (goTo.running()) return;
      goTo.start(lowB.x, lowB.y, 0, true, 2.0f / 3);   // A -> B at 2/3 of Go-to's speed
      goToStep(GO_B);
      return;

    case GO_B:      // at B: keep going straight on, the direction A -> B, to the wall
      if (goTo.running()) return;
      faceAngle = atan2(lowB.y - lowA.y, lowB.x - lowA.x);
      goToStep(DRIVE_IN);
      return;

    case GO_RAMP:   // Go-to drives; when it arrives, face up the ramp
      if (goTo.running()) return;
      face(atan2(platformSpot.y - rampBottom.y, platformSpot.x - rampBottom.x));
      return;

    case FACE:      // turn in place, exactly like Go-to's AIM step
      if (fabs(errDeg) < goTo.aimDeg) {
        drive.stop();
        if (goal == HIGH_GOAL && !climbed) {
          goToStep(CLIMB);
        } else {
          arm.moveTo(goal == LOW_GOAL ? ARM_SCORE : ARM_DOWN);
          goToStep(ARM);
        }
        return;
      }
      drive.set(0, pose.turnSign * (errDeg > 0 ? goTo.maxTurn : -goTo.maxTurn));
      return;

    case CLIMB: {   // wall following up the ramp, front ToF off; stop level with the basket
      float dx = platformSpot.x - rampBottom.x, dy = platformSpot.y - rampBottom.y, len = hypot(dx, dy);
      float upMm = ((pose.x - rampBottom.x) * dx + (pose.y - rampBottom.y) * dy) / len / vpm();
      float toGoMm = len / vpm() - upMm;
      if (toGoMm <= 0) {
        climbed = true;
        face(atan2(ny, nx));   // face the platform edge (toward the floor, over the basket)
        return;
      }
      wall.step(climbLeftWall, false);
      if (millis() - lastPrint >= 500) {
        lastPrint = millis();
        Serial.printf("score  climbing: %.0f mm to go\n", toGoMm);
      }
      return;
    }

    case ARM:       // robot still: wait for the arm to get there
      if (arm.servo.angle == arm.targetDeg()) goToStep(DRIVE_IN);
      return;

    case DRIVE_IN: {   // straight forward, holding the heading, until there
      bool there;
      if (goal == LOW_GOAL) {
        there = false;   // low goal: no sensor stop, just drive DRIVE_IN_MS (3 s) into the wall
      } else {
        float edgeMm = -((pose.x - gx) * nx + (pose.y - gy) * ny) / vpm();   // robot center -> platform edge
        there = edgeMm <= highContactMm;
      }
      if (there || inStep > DRIVE_IN_MS) {
        drive.stop();
        if (goal == LOW_GOAL) {   // low goal: at the wall -> arm to score, then open the claw half
          arm.moveTo(ARM_SCORE);
          goToStep(AT_WALL);
          return;
        }
        claw.setClosed(false);
        goToStep(RELEASE);
        return;
      }
      float turn = pose.turnSign * constrain(goTo.turnGain * errDeg, -goTo.maxTurn, goTo.maxTurn);
      drive.set(goal == LOW_GOAL ? goTo.speed * 2 / 3 : edgeSpeed, turn);   // low goal: B -> wall at 2/3 speed
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        Serial.printf("score  driving in: front ToF %u  heading off %+.0f deg\n", tof.front, errDeg);
      }
      return;
    }

    case AT_WALL:   // stopped at the wall: wait for the arm to reach SCORE, then open the claw half way
      if (arm.servo.angle != arm.targetDeg()) return;
      claw.openHalf();
      goToStep(RELEASE);
      return;

    case RELEASE:   // let the cube drop, then done (stays put: no backing up)
      if (inStep >= RELEASE_MS) {
        step = SCORE_IDLE;
        message = String(goalName) + ": DONE";
        Serial.printf("score  %s\n", message.c_str());
      }
      return;

    default:
      return;
  }
}
