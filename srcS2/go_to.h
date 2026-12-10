// Go to a point: drive to a Vive coordinate typed on the web page, using the pose (Vives + wheels, Kalman).
// Two steps, so the path is a straight shot:
//   aim   = direction from the robot to the target;  error = aim - heading
//   1. AIM:   error bigger than aimDeg -> stop and turn in place at full maxTurn until within aimDeg.
//   2. DRIVE: straight at the target, speed * min(1, distance / slowMm) (slows near the end),
//             small steering corrections: turn = turnGain * error (deg), capped at maxTurn.
//      Gets knocked off by more than 2 x aimDeg -> back to AIM. (The gap stops it flipping back and forth.)
//      Never re-aims within slowMm of the target: up close, Vive noise swings the direction a lot.
//   within arriveMm = arrived: stop.
//
// Obstacles (the "Bug 2" algorithm). The "line" = the straight path from where this trip started to the target.
//   DRIVE and the front ToF sees something closer than obstacleMm -> FOLLOW: walk around it with the wall
//   following (turns left, keeps the obstacle on the right). Remember how far from the target we were (the hit).
//   Leave FOLLOW (back to AIM) when the robot is back on the line (within leaveLineMm) AND at least
//   leaveCloserMm closer to the target than at the hit. Following longer than followMs = give up, stop.
//   Not checked near the target (within obstacleMm + 150 mm: the target may be next to a wall),
//   or on trips started with avoid = false (driving up the ramp: the front ToF sees the slope).
//
// Stops if the pose is lost (no Vive yet). Any drive command / autonomous on / STOP ends it.
#pragma once
#include "drive.h"
#include "pose.h"
#include "tof_link.h"
#include "autonomous.h"

struct GoTo {
  DiffDrive& drive;   ///< Drivetrain to move with.
  Pose& pose;         ///< Where the robot is (Vive units) and which way it faces.
  TofLink& tof;       ///< Front ToF: sees obstacles.
  Autonomous& wall;   ///< Wall following: walks around obstacles (its settings: wallMm, cornerTurn, ...).
  float speed;        ///< Forward speed far from the target (counts/s).
  float turnGain;     ///< Turn per degree of heading error (counts/s per deg). Wiggles toward the target? lower. Lazy turns? raise
  float maxTurn;      ///< Cap on the turn (counts/s).
  float aimDeg;       ///< Facing the target within this = start driving (deg). Overshoots the aim back and forth? raise.
  float slowMm;       ///< Start slowing down this far from the target (mm).
  float arriveMm;     ///< This close = arrived, stop (mm). Circles around the target? raise.
  float obstacleMm;   ///< Front ToF closer than this while driving = obstacle, go around it (mm). 0 = never.
  float leaveLineMm;  ///< Back within this of the line (mm) = can leave the obstacle. Never leaves? raise.
  float leaveCloserMm;  ///< ... and this much closer to the target than where it hit (mm). Leaves too early? raise.
  unsigned long followMs;  ///< Following an obstacle longer than this = give up, stop (ms).

  bool on = false;
  bool aiming = true;               // true = step 1 (turning in place), false = step 2 (driving)
  bool avoidNow = true;             // this trip watches for obstacles
  bool following = false;           // true = walking around an obstacle (wall following)
  float targetX = 0, targetY = 0;   // Vive units
  float startX = 0, startY = 0;     // where this trip started (one end of the line)
  float hitX = 0, hitY = 0;         // where the obstacle was hit
  float hitDistMm = 0;              // distance to the target at the hit (mm)
  unsigned long followStart = 0, lastPrint = 0;
  float arriveNow = 0;              // arrive distance for this trip (mm): arriveMm, or what start() was given

  // go to (x, y) in Vive units. arrive > 0: stop within this (mm) instead of arriveMm.
  // avoid = false: ignore the front ToF (driving up the ramp).
  void start(float x, float y, float arrive = 0, bool avoid = true);
  void stop();                    // also stops the robot
  void update();                  // every loop(): does nothing while off
  bool running() { return on; }
  float distanceMm();             // robot -> target (mm)
  float offLineMm();              // robot -> the line from start to target (mm)
};
