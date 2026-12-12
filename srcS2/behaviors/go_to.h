// Go to a point: drive to a Vive coordinate typed on the web page, along a STRAIGHT LINE.
// The line = from where the robot was when the trip started, to the target. The robot tracks that line:
//   aim point = a spot on the line lookaheadMm ahead of the robot (measured along the line)
//   error     = direction to the aim point - heading
//     on the line   -> aim point straight ahead along the line -> error = how crooked the robot is to the line
//     off the line  -> aim point angles back toward it -> steers gently back onto the line
//   1. AIM (only at the start of a trip): stand still and turn in place at full maxTurn until pointing along the
//      line within aimDeg. Never turns in place again after that.
//   2. DRIVE: full speed the whole way (no slowing down), turn = turnGain * error (deg), capped at maxTurn.
//   Arrived = within arriveMm of the target, OR reached the end of the line (within arriveMm of it, even if a bit
//   to the side). The aim point is always ahead, so it never circles around the target.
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
#include "actuators/drive.h"
#include "location/pose.h"
#include "sensors/c3_link.h"
#include "wall_follow.h"

struct GoTo {
  DiffDrive& drive;   ///< Drivetrain to move with.
  Pose& pose;         ///< Where the robot is (Vive units) and which way it faces.
  TofLink& tof;       ///< Front ToF: sees obstacles.
  Autonomous& wall;   ///< Wall following: walks around obstacles (its settings: wallMm, cornerTurn, ...).
  float speed;        ///< Forward speed far from the target (counts/s).
  float turnGain;     ///< Turn per degree of heading error (counts/s per deg). Wiggles toward the target? lower. Lazy turns? raise
  float maxTurn;      ///< Cap on the turn (counts/s).
  float aimDeg;       ///< Facing the target within this = start driving (deg). Overshoots the aim back and forth? raise.
  float arriveMm;     ///< This close to the target (or to the end of the line) = arrived, stop (mm).
  float lookaheadMm;  ///< Aim this far ahead along the line (mm). Weaves across the line? raise. Gets back to it slowly? lower.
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
  float speedNow = 0;               // speed for this trip (counts/s): speed x speedScale
  float arriveNow = 0;              // arrive distance for this trip (mm): arriveMm, or what start() was given

  // go to (x, y) in Vive units. arrive > 0: stop within this (mm) instead of arriveMm.
  // avoid = false: ignore the front ToF (driving up the ramp).
  // speedScale: this trip at speed x speedScale (e.g. 2/3 = slower).
  void start(float x, float y, float arrive = 0, bool avoid = true, float speedScale = 1);
  void stop();                    // also stops the robot
  void update();                  // every loop(): does nothing while off
  bool running() { return on; }
  float distanceMm();             // robot -> target (mm)
  float offLineMm();              // robot -> the line from start to target (mm)
};
