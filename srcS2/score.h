// Score: drop the cube in OUR team's goal (web buttons + team button), start to finish on its own.
// Driving uses Go-to's settings (speed, maxTurn, aimDeg, turnGain), so tune Go-to first.
//
// LOW goal (opening in the end wall). Two points you read off the Vive on the field, on a straight line into the goal:
//      end wall ┃◀━━━━━━━━ B ━━━━━━━━━━━━━━ A
//   GO_A      Go-to A (out in front of the goal)
//   GO_B      Go-to B (close to the goal) at 2/3 speed. This trip starts at A, so it drives the line A -> B: lined up
//   DRIVE_IN  B -> wall at 2/3 speed: straight on in the direction A -> B for 3 s, into the wall, then stop
//   AT_WALL   arm to SCORE, wait until it's there
//   RELEASE   claw opens HALF (a full open can catch), wait 0.5 s. Done: it stays there.
//
// HIGH goal (basket on the platform edge):
//   WALL      wall following (right wall) until the robot crosses our team's x (highRedX / highBlueX)
//             while y is below highMaxY
//   TURN      turn LEFT at 2/3 of Go-to's maxTurn until facing exactly away from the top wall (90 deg from it),
//             checked with the Vive only: within TURN_TOL_DEG (3 deg) = done
//   ARM       arm all the way DOWN, wait until it's there
//   DRIVE_IN  straight forward for 3 s at the same speed as the low goal's B -> wall (2/3 of Go-to's), then stop
//   RELEASE   claw opens fully, wait 0.5 s. Done.
//
// FACE BEACON: turn in place LEFT (same speed as the high goal's turn) until the beacon reads anything (25 or 662 Hz),
//   then stop.  SPIN_BEACON
//   The beacon reading lags, so it overshoots: turn back RIGHT, same speed, for beaconBackMs, then stop.  BEACON_BACK
// BEACON + SCORE: same turn (and turn back), but only stops at 25 Hz (low goal live), then scores the LOW goal.
//
// Any drive command / STOP / Autonomous / Go-to ends it. A step taking too long = give up (stop).
#pragma once
#include "drive.h"
#include "pose.h"
#include "go_to.h"
#include "autonomous.h"
#include "field_map.h"
#include "arm.h"
#include "claw.h"
#include "tof_link.h"
#include "beacon.h"

enum GoalType { LOW_GOAL, HIGH_GOAL, FACE_BEACON, BEACON_LOW_GOAL };
enum ScoreStep { SCORE_IDLE, GO_A, GO_B, WALL, TURN, ARM, DRIVE_IN, AT_WALL, RELEASE, SPIN_BEACON, BEACON_BACK };

struct Score {
  DiffDrive& drive;
  Pose& pose;
  GoTo& goTo;         ///< Drives to A and B; Score also borrows its speed + turning settings.
  Autonomous& wall;   ///< Wall following (right wall) for the high goal.
  FieldMap& field;    ///< Which way the top wall runs (for the high goal's 90 deg turn).
  Arm& arm;
  Claw& claw;
  TofLink& tof;
  Beacon& beacon;     ///< IR beacon (face beacon / beacon + score).

  // ---- low goal ----
  MapPoint redLowA;       ///< Red low goal, point A: out in front of the goal (Vive units).
  MapPoint redLowB;       ///< Red low goal, point B: close to the goal, on the straight line from A into it (Vive units).
  MapPoint blueLowA;      ///< Blue low goal, point A.
  MapPoint blueLowB;      ///< Blue low goal, point B.
  // ---- high goal ----
  float highRedX;         ///< Red team: wall-follow until the robot's x crosses this (Vive units).
  float highBlueX;        ///< Blue team: same.
  float highMaxY;         ///< ... and only counts while y is smaller than this (Vive units).
  // ---- beacon ----
  unsigned long beaconBackMs;   ///< After the beacon is seen: turn back right this long (ms) to undo the overshoot.

  ScoreStep step = SCORE_IDLE;
  GoalType goal = LOW_GOAL;
  const char* goalName = "";
  float faceAngle = 0;           // heading to turn to / hold (rad)
  MapPoint lowA = {0, 0}, lowB = {0, 0};   // this run's low goal points
  float stopX = 0;               // this run's high goal x
  float lastX = 0;               // x last loop (to see it cross stopX)
  int seenHz = 0;                // beacon frequency it stopped on
  bool red = true;               // this run's team (beacon + score starts the low goal with it)
  unsigned long stepStart = 0, lastPrint = 0;
  String message = "--";         // for the web page

  bool start(GoalType type, bool red);   // red = we're red team. false (+ message) if no Vive fix
  void stop();                 // also stops the robot
  void update();               // every loop(): does nothing while idle
  bool running() { return step != SCORE_IDLE; }

  const char* stepName();
  void goToStep(ScoreStep s);
};
