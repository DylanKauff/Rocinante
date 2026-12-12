// Pose: where the robot is (x, y in Vive units) and which way it faces (theta), straight from the two Vives.
// No wheels, no filter blending: each Vive is already smoothed (its last 5 readings, worst one dropped).
//   position = midpoint of the two Vives, moved viveForwardMm forward (to the point the robot turns around)
//   heading  = the line from the right Vive to the left Vive, turned 90 deg (that line points to the robot's left)
// A Vive loses its fix (blocked, someone walks past) -> keep the last pose for HOLD_MS, then valid = false
// (Go-to / Score stop until both Vives are back).
#pragma once
#include <Arduino.h>
#include "sensors/vive.h"

struct Pose {
  Vive& viveLeft;            ///< Back-left Vive.
  Vive& viveRight;           ///< Back-right Vive.
  float viveForwardMm;       ///< From the Vives' midpoint forward to the point the robot turns around (mm).
  float vivePerMm;           ///< Vive units per mm (measured: 900 mm = ~1350 Vive units).
  int turnSign;              ///< +1. Robot turns left but the map arrow turns right? -1 (the Vive's axes are mirrored).
  unsigned long printMs;     ///< Print the pose to serial every printMs (ms). 0 = off.

  // ---- results ----
  float x = 0, y = 0;        // robot center (Vive units)
  float theta = 0;           // heading (radians, counterclockwise from the Vive's +x axis)
  bool valid = false;        // true = both Vives seen recently
  float viveSpacing = 0;     // distance between the two Vives (Vive units): should stay ~ 175 mm x vivePerMm

  unsigned long lastSeen = 0, lastPrint = 0;

  void begin() {}    // nothing to set up (kept so setup() doesn't change)
  void update();     // every loop()
  float headingDeg() { return degrees(theta); }
};
