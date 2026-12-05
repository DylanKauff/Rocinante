// Autonomous: follow the wall on the robot's RIGHT side, around and around.
//   corner ahead (front close)   -> spin left in place
//   no wall on the right         -> curve right to find one
//   wall on the right            -> drive forward, steering to keep wallMm from it
//   no ToF data from the C3      -> stop
#pragma once
#include "drive.h"
#include "tof_link.h"

struct Autonomous {
  DiffDrive& drive;   ///< Drivetrain to move with.
  TofLink& tof;       ///< Distances from the C3 (left, front, right in mm).
  int wallMm;         ///< Distance to keep from the right wall (mm).
  int cornerMm;       ///< Front closer than this = corner ahead: spin left (mm).
  float speed;        ///< Forward speed while following (counts/s).
  float kp;           ///< Steering per mm of wall error (counts/s per mm). Wobbles? Lower it.
  float maxTurn;      ///< Steering limit while driving forward (counts/s).
  float spinTurn;     ///< Spin rate at a corner (counts/s).

  bool on = false;
  unsigned long lastPrint = 0;

  void start();
  void stop();     // also stops the robot
  void update();   // every loop(): does nothing while off
  bool running() { return on; }
};
