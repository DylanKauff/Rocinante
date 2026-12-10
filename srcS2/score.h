// Score: drop the cube in a goal (web buttons + team button), start to finish on its own.
// Which goal: always OUR team's color (red team -> red low goal / red ramp + red high goal).
//
// LOW goal (in the end wall):
//   START     arm UP, Go-to our team's low goal spot (redLowSpot / blueLowSpot, Vive units, picked on the field),
//             within startArriveMm
//   SQUARE    turn in place to face the end wall square on (perpendicular to it) (within alignDeg; gives up after squareMs and goes anyway)
//   SETTLE    stand still pauseMs so the Vive heading catches up, check again: still off -> SQUARE again
//   ARM_MOVE  arm to SCORE angle, wait until it's there + settleMs
//   DRIVE_IN  straight in, holding the heading, until the FRONT ToF reads lowTofMm (ToF reads nothing ->
//             the Vive: robot center lowContactMm from the goal). After driveInMs: pushed against it = there
//   RELEASE   claw opens HALF (a full open can catch), wait settleMs
//   BACK_OUT  straight back backMm, arm UP. Done.
//
// HIGH goal (basket on the platform's edge, next to the top of the ramp): go UP THE RAMP, then drop it over the edge
//   TO_RAMP   arm UP, Go-to the floor in front of the ramp (rampBottomMm before it, middle of its width)
//   SQUARE    face straight up the ramp (+ SETTLE)
//   CLIMB     WALL FOLLOWING up the ramp along the top wall (the field's side wall), front ToF off (it sees the
//             slope as a wall). Red ramp: top wall on the robot's LEFT; blue ramp: on its RIGHT.
//             Stops when the Vive says it has come far enough up: beside the basket, on the platform.
//   SQUARE    face the platform edge, over the basket (+ SETTLE)
//   ARM_MOVE  arm DOWN, wait until it's there + settleMs
//   DRIVE_IN  creep toward the edge until the robot center is highContactMm from it (Vive)
//   RELEASE   claw opens fully, wait settleMs
//   BACK_OUT  back away from the edge backMm, arm UP. Done (still on the platform).
//
// Any drive command / STOP / Autonomous / Go-to ends it. A Go-to step longer than stepMs = give up (stop).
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
enum ScoreStep { SCORE_IDLE, START, TO_RAMP, CLIMB, SQUARE, SETTLE, ARM_MOVE, DRIVE_IN, RELEASE, BACK_OUT };

struct Score {
  DiffDrive& drive;   ///< Drivetrain.
  Pose& pose;         ///< Where the robot is + which way it faces.
  GoTo& goTo;         ///< Drives to the line-up points / ramp.
  Autonomous& wall;   ///< Wall following: up the ramp along the top wall.
  FieldMap& field;    ///< Where the goals and ramps are.
  Arm& arm;           ///< Arm (up while driving, score/down at the goal).
  Claw& claw;         ///< Claw (holding the cube; opens at the goal).
  TofLink& tof;       ///< Front ToF: how far the goal is when driving in.
  MapPoint redLowSpot;    ///< Red low goal: Go-to here first (Vive units), then face the wall and drive straight in.
  MapPoint blueLowSpot;   ///< Blue low goal: same.
  float startArriveMm;  ///< Must reach the low goal spot within this (mm). Tighter = lined up better with the opening.
  float rampBottomMm;   ///< High goal: wait this far before the foot of the ramp (mm), then face up it.
  float platformInMm;   ///< High goal: the spot on the platform beside the basket, this far in from the edge (mm).
  float alignDeg;     ///< Facing the goal within this = lined up (deg).
  float alignTurn;    ///< Max turn while squaring up / driving in (counts/s).
  float holdGain;     ///< Turn per degree off the goal's direction (counts/s per deg).
  unsigned long squareMs;   ///< Give up squaring after this and go anyway (ms).
  unsigned long pauseMs;    ///< Stand still this long after squaring, then check the heading again (ms).
  float driveSpeed;   ///< Speed driving straight in (counts/s). Slow = gentle on the cube.
  float lowContactMm;    ///< Low goal backup (ToF sees nothing): robot center this far from the goal = there (mm).
  float highContactMm;   ///< High goal: robot center this far from the platform edge = there, stop (mm). Measure arm DOWN.
  float lowTofMm;     ///< Low goal: front ToF reads this = there, stop (mm). 0 = use the Vive (lowContactMm) instead.
  float highTofMm;    ///< High goal: front ToF reads this = there, stop (mm). 0 = use the Vive (highContactMm) instead.
  unsigned long driveInMs;  ///< Drive in at most this long (ms): pressed against the goal = there.
  unsigned long settleMs;   ///< Pause after the arm arrives, and after the claw opens (ms).
  float backMm;       ///< Back out this far after dropping (mm).
  float backSpeed;    ///< Backing speed (counts/s).
  unsigned long stepMs;     ///< A Go-to step taking longer than this = give up, stop (ms).

  ScoreStep step = SCORE_IDLE;
  ScoreStep afterSquare = ARM_MOVE;   // what comes after SQUARE: CLIMB (facing up the ramp) or ARM_MOVE
  GoalType goal = LOW_GOAL;
  const char* goalName = "";
  float gx = 0, gy = 0;          // goal center (Vive units)
  float nx = 0, ny = 0;          // unit direction from the goal line out onto the floor
  float faceAngle = 0;           // heading to square up to (rad)
  MapPoint rampBottom = {0, 0}, platformSpot = {0, 0};   // high goal: ramp foot + top (Vive units)
  bool climbLeftWall = false;    // the top wall is on the robot's left going up this ramp (red ramp)
  float backX = 0, backY = 0;    // where backing out started
  unsigned long stepStart = 0, armArrived = 0, lastPrint = 0;
  bool closeTof = false;         // the front ToF read under 100 mm during this drive-in
  unsigned long squareStart = 0; // when squaring first started (SQUARE <-> SETTLE share the squareMs limit)
  String message = "--";         // for the web page

  bool start(GoalType type, bool red);   // red = we're red team. false (+ message) if no Vive fix
  void stop();                 // also stops the robot
  void update();               // every loop(): does nothing while idle
  bool running() { return step != SCORE_IDLE; }
  const char* stepName();

  void goToStep(ScoreStep s);
  void squareTo(float angle, ScoreStep next);   // start squaring up to angle, then go to next
  void squared();                               // squaring done: on to afterSquare
  float vpm() { return pose.vivePerMm; }
};
