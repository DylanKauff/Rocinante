// Go to a point: drive to a Vive coordinate typed on the web page, using the pose (Vives + wheels, Kalman).
// One formula, always on (smooth, no switching between "turn" and "drive"):
//   aim      = direction from the robot to the target;  error = aim - heading
//   turn     = turnGain * error (deg), capped at maxTurn                 turns toward the target
//   speed    = max(minSpeed, speed * cos(error)) * min(1, distance / slowMm)
//              -> arcs around when facing away (never a skid spin), drives once roughly facing it, slows near the end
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
  float minSpeed;     ///< Keep rolling forward at least this while turning (counts/s): arcs instead of spinning in place,
                      ///< which skids the fixed front wheels. Swings too wide around the target? lower.
  float slowMm;       ///< Start slowing down this far from the target (mm).
  float arriveMm;     ///< This close = arrived, stop (mm). Circles around the target? raise.

  bool on = false;
  float targetX = 0, targetY = 0;   // Vive units
  unsigned long lastPrint = 0;

  void start(float x, float y);   // go to (x, y) in Vive units
  void stop();                    // also stops the robot
  void update();                  // every loop(): does nothing while off
  bool running() { return on; }
  float distanceMm();             // robot -> target (mm)
};
