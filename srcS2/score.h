// Score: drop the cube in OUR team's goal (web buttons + team button), start to finish on its own.
// Moves and turns exactly like Go-to (its speed, maxTurn, aimDeg, turnGain), so tune Go-to first.
//
// LOW goal (opening in the end wall). Two points you read off the Vive on the field, on a straight line into the goal:
//      end wall ┃◀━━━━━━━━ B ━━━━━━━━━━━━━━ A
//   GO_A      arm UP, Go-to A (out in front of the goal)
//   GO_B      Go-to B (close to the goal). This trip starts at A, so it drives the line A -> B: lined up with the goal
//   ARM       arm to SCORE, wait until it's there (robot stopped at B)
//   DRIVE_IN  B -> C: straight on in the direction A -> B until it hits the wall: the front ToF reads lowTofMm,
//             or the reading drops out right at the wall, or 3 s (pushed against it = there)
//   RELEASE   claw opens HALF (a full open can catch). Done: it stays there, no backing up.
//
// HIGH goal (basket on the platform's edge, next to the top of the ramp): up our ramp, drop it over the edge
//   GO_RAMP   arm UP, Go-to the floor rampBottomMm before the foot of our ramp
//   FACE      face straight up the ramp
//   CLIMB     wall following up the ramp along the top wall (front ToF off: it sees the slope as a wall),
//             until level with the basket (platformInMm in from the edge)
//   FACE      face the platform edge
//   ARM       arm DOWN, wait until it's there
//   DRIVE_IN  slowly (edgeSpeed) toward the edge until the robot center is highContactMm from it (Vive), or 3 s
//   RELEASE   claw opens fully. Done.
//
// Any drive command / STOP / Autonomous / Go-to ends it. Any step longer than 15 s = give up (stop).
#pragma once
#include "drive.h"
#include "pose.h"
#include "go_to.h"
#include "autonomous.h"
#include "field_map.h"
#include "arm.h"
#include "claw.h"
#include "tof_link.h"

enum GoalType { LOW_GOAL, HIGH_GOAL };
enum ScoreStep { SCORE_IDLE, GO_A, GO_B, GO_RAMP, FACE, CLIMB, ARM, DRIVE_IN, RELEASE };

struct Score {
  DiffDrive& drive;
  Pose& pose;
  GoTo& goTo;         ///< Drives to the spots; Score also borrows its speed + turning settings.
  Autonomous& wall;   ///< Wall following: up the ramp.
  FieldMap& field;    ///< Which way the walls / platform edge face.
  Arm& arm;
  Claw& claw;
  TofLink& tof;       ///< Front ToF: stops at the low goal wall.

  // ---- low goal ----
  MapPoint redLowA;       ///< Red low goal, point A: out in front of the goal (Vive units).
  MapPoint redLowB;       ///< Red low goal, point B: close to the goal, on the straight line from A into it (Vive units).
  MapPoint blueLowA;      ///< Blue low goal, point A.
  MapPoint blueLowB;      ///< Blue low goal, point B.
  float lowTofMm;         ///< Drive in until the front ToF reads this (mm). Hits the wall too hard? raise.
  // ---- high goal ----
  float rampBottomMm;     ///< Wait this far before the foot of our ramp (mm), then face up it.
  float platformInMm;     ///< Stop climbing level with the basket, this far in from the platform edge (mm).
  float highContactMm;    ///< Creep until the robot center is this far from the platform edge (mm). Too small = falls off!
  float edgeSpeed;        ///< Creeping speed toward the platform edge (counts/s).

  ScoreStep step = SCORE_IDLE;
  GoalType goal = LOW_GOAL;
  const char* goalName = "";
  float gx = 0, gy = 0;          // goal center (Vive units)
  float nx = 0, ny = 0;          // unit direction from the goal line out onto the floor
  float faceAngle = 0;           // heading to face / hold (rad)
  MapPoint lowA = {0, 0}, lowB = {0, 0};   // this run's low goal points
  MapPoint rampBottom = {0, 0}, platformSpot = {0, 0};   // high goal: ramp foot + top (Vive units)
  bool climbLeftWall = false;    // the top wall is on the robot's left going up (red ramp)
  bool climbed = false;          // high goal: already up the ramp (the next FACE is toward the edge)
  bool closeTof = false;         // the front ToF read under 100 mm this drive-in
  unsigned long stepStart = 0, lastPrint = 0;
  String message = "--";         // for the web page

  bool start(GoalType type, bool red);   // red = we're red team. false (+ message) if no Vive fix
  void stop();                 // also stops the robot
  void update();               // every loop(): does nothing while idle
  bool running() { return step != SCORE_IDLE; }

  const char* stepName();
  void goToStep(ScoreStep s);
  void face(float angle);      // start turning to face angle
  float vpm() { return pose.vivePerMm; }
};
