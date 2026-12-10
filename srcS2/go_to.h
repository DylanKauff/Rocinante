// Go to a point: drive to a Vive coordinate typed on the web page, using the pose (Vives + wheels, Kalman).
// Two steps, so the path is a straight shot:
//   aim   = direction from the robot to the target;  error = aim - heading
//   1. AIM:   error bigger than aimDeg -> stop and turn in place at full maxTurn until within aimDeg.
//   2. DRIVE: straight at the target, speed * min(1, distance / slowMm) (slows near the end),
//             small steering corrections: turn = turnGain * error (deg), capped at maxTurn.
//      Gets knocked off by more than 2 x aimDeg -> back to AIM. (The gap stops it flipping back and forth.)
//      Never re-aims within slowMm of the target: up close, Vive noise swings the direction a lot.
//   within arriveMm = arrived: stop.
// Stops if the pose is lost (no Vive yet). Any drive command / autonomous on / STOP ends it.
#pragma once
#include "drive.h"
#include "pose.h"

struct GoTo {
  DiffDrive& drive;   ///< Drivetrain to move with.
  Pose& pose;         ///< Where the robot is (Vive units) and which way it faces.
  float speed;        ///< Forward speed far from the target (counts/s).
  float turnGain;     ///< Turn per degree of heading error (counts/s per deg). Wiggles toward the target? lower. Lazy turns? raise
  float maxTurn;      ///< Cap on the turn (counts/s).
  float aimDeg;       ///< Facing the target within this = start driving (deg). Overshoots the aim back and forth? raise.
  float slowMm;       ///< Start slowing down this far from the target (mm).
  float arriveMm;     ///< This close = arrived, stop (mm). Circles around the target? raise.

  bool on = false;
  bool aiming = true;               // true = step 1 (turning in place), false = step 2 (driving)
  float targetX = 0, targetY = 0;   // Vive units
  unsigned long lastPrint = 0;

  void start(float x, float y);   // go to (x, y) in Vive units
  void stop();                    // also stops the robot
  void update();                  // every loop(): does nothing while off
  bool running() { return on; }
  float distanceMm();             // robot -> target (mm)
};
