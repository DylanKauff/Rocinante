// Score: drop the cube in the nearest low goal or high goal (web buttons), start to finish on its own.
//   1. LINE_UP   arm UP, Go-to a point lineUpMm straight out in front of the goal
//   2. START     Go-to a point startMm out, on the same line -> the robot arrives already facing the goal
//   3. SQUARE    small turn until facing the goal within alignDeg (gives up after squareMs and goes anyway)
//   4. ARM       low goal: arm to SCORE angle.  high goal: arm DOWN.  Wait until it's there + settleMs
//                (arm set BEFORE driving in, so it never swings while the robot moves)
//   5. DRIVE_IN  straight forward, holding that heading, until the robot center is contactMm from the goal
//                (or driveInMs passes: pushed up against the goal = there)
//   6. RELEASE   low goal: claw opens HALF (a full open can catch).  high goal: claw opens fully.  Wait settleMs
//   7. BACK_OUT  straight back backMm, then arm UP. Done.
// Lining up out front and driving straight in = no turning at the goal (the front wheels skid when turning).
// Any drive command / STOP / Autonomous / Go-to ends it. A navigation step longer than stepMs = give up (stop).
#pragma once
#include "drive.h"
#include "pose.h"
#include "go_to.h"
#include "field_map.h"
#include "arm.h"
#include "claw.h"

enum GoalType { LOW_GOAL, HIGH_GOAL };
enum ScoreStep { SCORE_IDLE, LINE_UP, START, SQUARE, ARM_MOVE, DRIVE_IN, RELEASE, BACK_OUT };

struct Score {
  DiffDrive& drive;   ///< Drivetrain.
  Pose& pose;         ///< Where the robot is + which way it faces.
  GoTo& goTo;         ///< Drives to the line-up points.
  FieldMap& field;    ///< Where the goals are.
  Arm& arm;           ///< Arm (up while driving, score/down at the goal).
  Claw& claw;         ///< Claw (holding the cube; opens at the goal).
  float lineUpMm;     ///< First point: this far straight out from the goal (mm).
  float startMm;      ///< Second point, same line, closer (mm). Driving lineUp -> start lines the robot up.
  float alignDeg;     ///< Facing the goal within this = lined up (deg).
  float alignTurn;    ///< Max turn while squaring up / driving in (counts/s).
  float holdGain;     ///< Turn per degree off the goal's direction (counts/s per deg).
  unsigned long squareMs;   ///< Give up squaring after this and drive in anyway (ms).
  float driveSpeed;   ///< Speed driving straight in (counts/s). Slow = gentle on the cube.
  float lowContactMm;    ///< Low goal: robot center this far from the goal opening = there, stop (mm). Measure arm at SCORE.
  float highContactMm;   ///< High goal: robot center this far from the platform edge = there, stop (mm). Measure arm DOWN.
  unsigned long driveInMs;  ///< Drive in at most this long (ms): pressed against the goal = there.
  unsigned long settleMs;   ///< Pause after the arm arrives, and after the claw opens (ms).
  float backMm;       ///< Back out this far after dropping (mm).
  float backSpeed;    ///< Backing speed (counts/s).
  unsigned long stepMs;     ///< A navigation step taking longer than this = give up, stop (ms).

  ScoreStep step = SCORE_IDLE;
  GoalType goal = LOW_GOAL;
  const char* goalName = "";
  float gx = 0, gy = 0;          // goal center (Vive units)
  float nx = 0, ny = 0;          // unit direction from the goal out into the field
  float faceAngle = 0;           // heading that faces the goal (rad)
  float backX = 0, backY = 0;    // where backing out started
  unsigned long stepStart = 0, armArrived = 0, lastPrint = 0;
  String message = "--";         // for the web page

  bool start(GoalType type);   // false (+ message) if there's no Vive fix
  void stop();                 // also stops the robot
  void update();               // every loop(): does nothing while idle
  bool running() { return step != SCORE_IDLE; }
  const char* stepName();

  void goToStep(ScoreStep s);
  float vpm() { return pose.vivePerMm; }
};
