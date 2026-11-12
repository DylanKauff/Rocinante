// Face the beacon using the IR sensor on a servo ("turret"):
//   SCAN        robot still; servo sweeps 0 -> 180 deg in steps. At each step, wait for the
//               servo + beacon reading to settle, then record the FIRST and LAST angle
//               where the beacon was seen.
//   (aim)       beacon bearing = middle of that window -> point the servo at it.
//   TURN_ROBOT  spin the robot by (bearing - 90) degrees using encoder counts, re-center servo.
//   DONE
// Robot rotation is measured with angle() = right count - left count (grows when turning left).

#include <Arduino.h>
#include "face_beacon.h"
#include "../turret.h"
#include "../beacon.h"
#include "../drivetrain/diff_drive.h"
#include "../drivetrain/encoder.h"

static const int SCAN_STEP_DEG = 5;           // servo step size
static const unsigned long SETTLE_MS = 150;   // wait after each servo move before reading
static const float TURN_SPEED = 0;            // counts/s for spinning the robot — set at lab (slow)
static const float COUNTS_PER_DEG = 0;        // angle() counts per degree of robot rotation — measure at lab

enum State { SCAN, TURN_ROBOT, DONE };
static State state = DONE;

static int scanAngle = 0;            // where the servo is in the sweep
static int firstSeen = -1;           // first angle the beacon was seen (-1 = not yet)
static int lastSeen  = -1;           // last angle the beacon was seen
static unsigned long lastStep = 0;   // millis() when the servo last moved

static long turnTarget = 0;          // angle() value we're turning the robot to
static bool turnLeft = true;         // which way the robot is turning

// how far the robot has rotated, in encoder counts (+ = turned left)
static long angle() {
  return encoderCount(RIGHT) - encoderCount(LEFT);
}

static bool seeBeacon() {
  return beaconFrequency() != 0;
}

void faceBeaconStart() {
  diffDriveStop();
  scanAngle = 0;
  firstSeen = -1;
  lastSeen  = -1;
  turretSetAngle(scanAngle);
  lastStep = millis();
  state = SCAN;
}

bool faceBeaconUpdate() {
  switch (state) {

    case SCAN: {
      // still waiting for the servo to settle? come back next loop
      if (millis() - lastStep < SETTLE_MS) break;

      // STEP A: servo is settled at scanAngle. Is the beacon there?
      if (seeBeacon()) {
        if (firstSeen < 0) firstSeen = ___;
        lastSeen = ___;
      }

      // STEP B: move on to the next angle (if there is one)
      scanAngle += SCAN_STEP_DEG;
      if (scanAngle <= 180) {
        turretSetAngle(scanAngle);
        lastStep = millis();
        break;
      }

      // STEP C: sweep finished. Never saw it? scan again.
      if (firstSeen < 0) {
        faceBeaconStart();
        break;
      }

      // STEP D: beacon is in the middle of the window -> point the sensor at it
      int bearing = ___;
      turretSetAngle(bearing);

      // STEP E: how far must the ROBOT turn so its front faces that way? (+ = left)
      float turnDeg = ___;
      turnTarget = angle() + (long)(turnDeg * COUNTS_PER_DEG);
      turnLeft = (turnDeg > 0);
      state = TURN_ROBOT;
      break;
    }

    case TURN_ROBOT: {
      // STEP F: spin toward the target, stop when we reach it
      bool reached;
      if (turnLeft) {
        diffDriveSet(0, TURN_SPEED);
        reached = ___;
      } else {
        diffDriveSet(0, -TURN_SPEED);
        reached = ___;
      }

      if (reached) {
        diffDriveStop();
        turretSetAngle(90);      // robot faces the beacon now, so sensor looks straight ahead
        state = DONE;
      }
      break;
    }

    case DONE:
      break;
  }
  return state == DONE;
}
