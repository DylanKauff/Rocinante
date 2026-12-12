// Autonomous: follow the wall on the robot's RIGHT side, around and around. One formula, always on:
//   wall term = steer to keep wallMm from the right wall (P), capped at maxTurn
//   closeness = how close the front wall is: 0 at frontStartMm or farther, 1 at frontStopMm or closer
//   speed     = speed * (1 - closeness)                          slows as the front wall gets close
//   turn      = wall term * (1 - closeness) + cornerTurn * closeness   wall steering fades out, left turn fades in
// So a corner is a smooth left arc; turning in place only happens at frontStopMm. No wall on the right
// (ToF reads 0) = treat it as noWallMm away -> firm right curve around the wall's end.
// No ToF data from the C3 -> stop.
#pragma once
#include "actuators/drive.h"
#include "sensors/c3_link.h"

struct Autonomous {
  DiffDrive& drive;   ///< Drivetrain to move with.
  TofLink& tof;       ///< Distances from the C3 (left, front, right in mm).
  int wallMm;         ///< Distance to keep from the right wall (mm).
  float speed;        ///< Forward speed with nothing ahead (counts/s).
  float kp;           ///< Steering per mm of wall error (counts/s per mm). Weaves along the wall? Lower it.
  float maxTurn;      ///< Cap on the wall steering (counts/s). Wraps around wall ends too wide? raise.
  int frontStartMm;   ///< Front wall closer than this starts the corner (mm). Corner too close to the wall? raise.
  int frontStopMm;    ///< Front wall this close = stopped, turning left in place only (mm).
  float cornerTurn;   ///< Left turn when the front wall is at frontStopMm (counts/s). Bigger = tighter corner arc.
  int noWallMm;       ///< Right ToF sees nothing = pretend the wall is this far (mm). Over ~wallMm + maxTurn/kp = full maxTurn.

  bool on = false;
  unsigned long lastPrint = 0;

  void start();
  void stop();     // also stops the robot
  void update();   // every loop(): does nothing while off
  // One wall-following step, on or off (Go-to uses it around obstacles, Score up the ramp).
  // leftWall = follow the wall on the LEFT (mirror image: corners turn right). useFront = false: ignore the
  // front ToF (on the ramp it sees the slope as a wall).
  void step(bool leftWall = false, bool useFront = true);
  bool running() { return on; }
};
