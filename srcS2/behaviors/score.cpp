#include <Arduino.h>
#include "score.h"

const unsigned long STEP_MS = 15000;     // any step longer than this = give up
const unsigned long WALL_MS = 60000;     // high goal: wall following longer than this = give up
const unsigned long DRIVE_IN_MS = 3000;  // drive straight in for this long, then stop
const unsigned long RELEASE_MS = 500;    // time for the cube to drop
const float TURN_TOL_DEG = 3;
const unsigned long BACK_UP_MS = 400;    // auto score: at A, back up this long (ms)
const unsigned long CLAW_MS = 500;       // auto score: time for the claw to close on the cube before lifting (ms)            // high goal: facing away from the wall within this = done turning

static float wrapAngle(float a) { return atan2(sin(a), cos(a)); }   // -pi..pi

const char* Score::stepName() {
  switch (step) {
    case GO_A:     return "going to A";
    case GO_B:     return "going to B (lining up)";
    case WALL:     return "wall following";
    case TURN:     return "turning left 90";
    case ARM:      return "arm down";
    case DRIVE_IN: return "driving in";
    case AT_WALL:  return "at the wall: arm to score";
    case RELEASE:  return "releasing";
    case SPIN_BEACON: return goal == FACE_BEACON ? "turning until the beacon is seen" : "turning until 25 Hz";
    case BEACON_BACK: return "turning back (overshoot)";
    case PREP:     return "arm down + claw open";
    case BACK_UP:  return "backing up";
    case GRAB:     return "closing the claw";
    case LIFT:     return "arm up";
    case SPIN_360: return "turning 360";
    default:       return "idle";
  }
}

void Score::goToStep(ScoreStep s) {
  step = s;
  stepStart = millis();
  message = String(goalName) + ": " + stepName();
  Serial.printf("score  %s\n", message.c_str());
}

bool Score::start(GoalType type, bool isRed) {
  red = isRed;
  if (type == FACE_BEACON) {   // beacon turn: no Vive needed to start
    goal = type;
    goalName = "face beacon";
    goToStep(SPIN_BEACON);
    return true;
  }
  if (type == BEACON_LOW_GOAL) {   // spin + score: the 360 is counted with the Vive heading
    if (!pose.valid) {
      message = "no Vive fix yet";
      return false;
    }
    goal = type;
    goalName = "spin + score";
    turned = 0;
    lastTheta = pose.theta;
    haveTheta = true;
    goToStep(SPIN_360);
    return true;
  }
  if (!pose.valid) {
    message = "no Vive fix yet";
    return false;
  }
  goal = type;
  if (type == AUTO_LOW_GOAL) goalName = red ? "red auto score" : "blue auto score";
  else if (type == LOW_GOAL) goalName = red ? "red low goal" : "blue low goal";
  else goalName = red ? "red high goal" : "blue high goal";

  if (type == LOW_GOAL || type == AUTO_LOW_GOAL) {
    lowA = red ? redLowA : blueLowA;
    lowB = red ? redLowB : blueLowB;
    if (type == AUTO_LOW_GOAL) {   // first: arm down + claw open (Go-to A once the arm is down)
      arm.moveTo(ARM_DOWN);
      claw.setClosed(false);
      goToStep(PREP);
    } else {
      goTo.start(lowA.x, lowA.y);
      goToStep(GO_A);
    }
  } else {
    stopX = red ? highRedX : highBlueX;
    lastX = pose.x;
    // facing away from the top wall = the direction from the top wall to the bottom wall (from the 4 corner Marks)
    float topX = (field.redTop.x + field.blueTop.x) / 2, topY = (field.redTop.y + field.blueTop.y) / 2;
    float botX = (field.redBottom.x + field.blueBottom.x) / 2, botY = (field.redBottom.y + field.blueBottom.y) / 2;
    faceAngle = atan2(botY - topY, botX - topX);
    goToStep(WALL);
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
  if (inStep > (step == WALL ? WALL_MS : STEP_MS)) {
    stop();
    message = String(goalName) + ": gave up (" + stepName() + " took too long)";
    Serial.printf("score  %s\n", message.c_str());
    return;
  }
  float errDeg = degrees(wrapAngle(faceAngle - pose.theta));   // + = need to turn left
  float slowSpeed = goTo.speed * 2 / 3;                         // B -> wall and the high goal drive-in

  switch (step) {
    // ---------------- low goal ----------------
    case PREP:      // auto score: wait for the arm to get down, then Go-to A
      if (arm.servo.angle != arm.targetDeg()) return;
      goTo.start(lowA.x, lowA.y);
      goToStep(GO_A);
      return;

    case GO_A:      // Go-to A; when it arrives, Go-to B (that trip's line runs A -> B, straight at the goal)
      if (goTo.running()) return;
      if (goal == AUTO_LOW_GOAL) {   // auto score: back up, grab, lift first
        goToStep(BACK_UP);
        return;
      }
      goTo.start(lowB.x, lowB.y, 0, true, 2.0f / 3);   // A -> B at 2/3 of Go-to's speed
      goToStep(GO_B);
      return;

    case BACK_UP:   // auto score: straight backward for BACK_UP_MS (same speed as B -> wall), then close the claw
      if (inStep < BACK_UP_MS) {
        drive.set(-slowSpeed, 0);
        return;
      }
      drive.stop();
      claw.setClosed(true);
      goToStep(GRAB);
      return;

    case GRAB:      // auto score: give the claw CLAW_MS to grip, then arm UP (it goes to SCORE at the wall)
      if (inStep < CLAW_MS) return;
      arm.moveTo(ARM_UP);
      goToStep(LIFT);
      return;

    case LIFT:      // auto score: arm UP -> Go-to B, and the rest is the LOW goal
      if (arm.servo.angle != arm.targetDeg()) return;
      goTo.start(lowB.x, lowB.y, 0, true, 2.0f / 3);   // -> B at 2/3 of Go-to's speed
      goToStep(GO_B);
      return;

    case GO_B:      // at B: keep going straight on, the direction A -> B, to the wall
      if (goTo.running()) return;
      faceAngle = atan2(lowB.y - lowA.y, lowB.x - lowA.x);
      goToStep(DRIVE_IN);
      return;

    // ---------------- high goal ----------------
    case WALL: {    // right-wall following until x crosses our team's x, with y below highMaxY
      float x = pose.x;
      bool crossed = (lastX - stopX) * (x - stopX) <= 0;   // x went from one side of stopX to the other
      lastX = x;
      if (pose.valid && crossed && pose.y < highMaxY) {
        drive.stop();
        goToStep(TURN);
        return;
      }
      wall.step();
      if (millis() - lastPrint >= 500) {
        lastPrint = millis();
        Serial.printf("score  wall following: x %.0f (stop at %.0f)  y %.0f (under %.0f)\n", x, stopX, pose.y, highMaxY);
      }
      return;
    }

    case TURN:      // turn LEFT at 2/3 of maxTurn until facing straight away from the top wall (Vive heading)
      if (fabs(errDeg) < TURN_TOL_DEG) {
        drive.stop();
        Serial.printf("score  facing away from the wall (%+.1f deg off)\n", errDeg);
        arm.moveTo(ARM_DOWN);
        goToStep(ARM);
        return;
      }
      drive.set(0, pose.turnSign * goTo.maxTurn * 2 / 3);   // always left (the wall is on the right)
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        Serial.printf("score  turning: %+.0f deg to go\n", errDeg);
      }
      return;

    case ARM:       // robot still: wait for the arm to get all the way down
      if (arm.servo.angle == arm.targetDeg()) goToStep(DRIVE_IN);
      return;

    // ---------------- beacon ----------------
    case SPIN_BEACON: {   // turn LEFT in place (high goal turn speed) until the beacon shows what we want
      bool seen = goal == FACE_BEACON ? beacon.freq != 0 : beacon.freq == LOW_GOAL_HZ;
      if (seen) {
        Serial.printf("score  beacon %d Hz: turn back %lu ms\n", beacon.freq, beaconBackMs);
        seenHz = beacon.freq;
        goToStep(BEACON_BACK);
        return;
      }
      drive.set(0, pose.turnSign * goTo.maxTurn * 2 / 3);   // same as the high goal's 90 deg turn
      return;
    }

    case SPIN_360: {   // spin + score: turn LEFT in place a full 360 (Vive heading), then the LOW goal
      if (!pose.valid) {
        haveTheta = false;   // Vive out: don't count, pick up again when it's back
      } else if (!haveTheta) {
        lastTheta = pose.theta;
        haveTheta = true;
      } else {
        turned += fabs(wrapAngle(pose.theta - lastTheta));   // add how far it turned since last loop
        lastTheta = pose.theta;
      }
      if (turned >= TWO_PI) {
        drive.stop();
        Serial.println("score  turned 360: low goal");
        if (!start(LOW_GOAL, red)) {   // lost the Vive: can't go to A
          step = SCORE_IDLE;
          message = "spin + score: turned 360, but no Vive fix";
        }
        return;
      }
      drive.set(0, pose.turnSign * goTo.maxTurn * 2 / 3);   // same as the high goal's 90 deg turn
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        Serial.printf("score  turning 360: %.0f deg so far\n", degrees(turned));
      }
      return;
    }

    case BEACON_BACK: {   // turn back RIGHT, same speed, for beaconBackMs (the beacon lags -> it overshot)
      if (inStep < beaconBackMs) {
        drive.set(0, -pose.turnSign * goTo.maxTurn * 2 / 3);
        return;
      }
      drive.stop();
      if (goal == BEACON_LOW_GOAL) {   // 25 Hz: the low goal is live -> score it
        if (!start(LOW_GOAL, red)) {   // no Vive fix: can't go to A
          step = SCORE_IDLE;
          message = "beacon + score: saw 25 Hz, but no Vive fix";
        }
        return;
      }
      step = SCORE_IDLE;
      message = "face beacon: facing it (" + String(seenHz) + " Hz)";
      return;
    }

    // ---------------- both ----------------
    case DRIVE_IN: {   // straight forward, holding the heading, for DRIVE_IN_MS, then stop
      if (inStep > DRIVE_IN_MS) {
        drive.stop();
        if (goal == LOW_GOAL || goal == AUTO_LOW_GOAL) {   // low goal: arm to score, then open the claw half
          arm.moveTo(ARM_SCORE);
          goToStep(AT_WALL);
        } else {                  // high goal: arm is already down, open the claw
          claw.setClosed(false);
          goToStep(RELEASE);
        }
        return;
      }
      float turn = pose.turnSign * constrain(goTo.turnGain * errDeg, -goTo.maxTurn, goTo.maxTurn);
      drive.set(slowSpeed, turn);
      if (millis() - lastPrint >= 200) {
        lastPrint = millis();
        Serial.printf("score  driving in: heading off %+.0f deg\n", errDeg);
      }
      return;
    }

    case AT_WALL:   // low goal, stopped at the wall: wait for the arm to reach SCORE, then open the claw half way
      if (arm.servo.angle != arm.targetDeg()) return;
      claw.openHalf();
      goToStep(RELEASE);
      return;

    case RELEASE:   // let the cube drop, then done (stays put)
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
