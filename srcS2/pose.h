// Pose: where the robot is (x, y in Vive units) and which way it faces (theta), from two Vives + the wheel encoders.
//   1. PREDICT  every periodMs the wheels move the estimate (dead reckoning); its uncertainty grows as it moves.
//   2. CORRECT  both Vives valid -> pose from the Vives; a simple Kalman filter blends it in (more trust = more pull).
//   3. SLIP     the Vive disagrees a lot slipConfirm times in a row -> the wheels are wrong (slip, push, lifted):
//               `slipping` = true and the pose follows the Vives directly. Every checkMs it checks whether the wheels
//               agree with the Vives again (within agreeMm); then it goes back to normal.
//   One far-off reading on its own = a Vive glitch: ignored.
//
// The two Vives sit at the BACK of the robot, left and right. The pose is the robot CENTER (middle of the wheel axle):
// the Vives' midpoint moved viveForwardMm forward.
#pragma once
#include <Arduino.h>
#include "drive.h"
#include "vive.h"

struct Pose {
  Vive& viveLeft;            ///< Back-left Vive.
  Vive& viveRight;           ///< Back-right Vive.
  Encoder& leftEnc;          ///< Left wheel encoder.
  Encoder& rightEnc;         ///< Right wheel encoder.
  float wheelDiameterMm;     ///< Drive wheel diameter (mm).
  float countsPerOutputRev;  ///< Encoder spec: counts per gearbox output shaft (= wheel) turn.
  float countsDivider;       ///< Spec counts / the edges we actually count. Measure: motor test "r" must turn the wheel once.
                             ///< Pose drifts ~4x too far/short when driving? this is the first suspect.
  float trackMm;             ///< Distance between the wheels (mm). Spin in place 360 deg: adjust until theta agrees.
  float viveSpacingMm;       ///< Distance between the two Vives (mm), measured.
  float viveForwardMm;       ///< From the Vives' midpoint forward to the wheel axle center (mm), measured.
  float vivePerMm;           ///< Vive units per mm. Calibrate: Mark distance redBottom->blueBottom (Vive units) / 3570.6 mm.
  int turnSign;              ///< +1. Robot turns left but the map arrow turns right? -1 (the Vive's axes are mirrored).
  float wheelErrMm;          ///< How far off the wheels get per 1 m driven, normally (mm). Bigger = trust Vive more.
  float wheelErrDeg;         ///< How far off the wheels' heading gets per 360 deg turned (deg).
  float viveErrMm;           ///< Noise of one Vive reading (mm). Bigger = trust the wheels more.
  float slipMm;              ///< Vive and estimate this far apart (mm) ...
  float slipDeg;             ///< ... or this far apart (deg) = a suspicious reading.
  int slipConfirm;           ///< This many suspicious readings in a row = slipping (fewer = Vive glitch, ignored).
  float agreeMm;             ///< While slipping: wheels and Vives within this over one checkMs (mm) = slip over.
  unsigned long checkMs;     ///< While slipping: compare wheels vs Vives over this long (ms).
  unsigned long periodMs;    ///< Run every periodMs (ms).
  unsigned long printMs;     ///< Print the pose to serial every printMs (ms). 0 = off.

  // ---- results ----
  float x = 0, y = 0;        // robot center (Vive units)
  float theta = 0;           // heading (radians, counterclockwise from the Vive's +x axis)
  bool valid = false;        // false until both Vives have been seen once
  bool slipping = false;     // true = wheels don't match the Vives: pose follows the Vives directly

  // ---- Vive-only pose (for the map + calibration) ----
  bool viveOk = false;
  float viveX = 0, viveY = 0, viveTheta = 0;
  float viveSpacing = 0;     // distance between the two Vives (Vive units)

  // ---- trackMm calibration: total turning since power-up, by the wheels and by the Vives (deg) ----
  float wheelTurnDeg = 0, viveTurnDeg = 0;
  float lastViveTheta = 0;
  bool haveLastVive = false;

  // ---- filter state ----
  float pPos = 0, pTheta = 0;      // uncertainty (variance) of the position and of the heading
  float rPos = 0, rTheta = 0;      // Vive noise (variance), from viveErrMm
  long lastL = 0, lastR = 0;       // encoder counts last step
  float mmPerCount = 0;            // wheel travel per counted edge (mm), worked out in begin()
  int badInARow = 0;
  float shadowX = 0, shadowY = 0, shadowTheta = 0;   // while slipping: wheels-only path since checkStart
  unsigned long checkStart = 0, lastRun = 0, lastPrint = 0;

  void begin();      // once in setup(), after drive.begin() and the Vives' begin()
  void update();     // every loop()
  float headingDeg() { return degrees(theta); }
  float errMm() { return sqrt(pPos) / vivePerMm; }   // 1-sigma position uncertainty (mm)

  bool readVives();      // Vive-only pose into viveX/viveY/viveTheta; false if a Vive has no fix
  void snapToVive();     // pose = Vive pose
  void startCheck();     // slipping: restart the wheels-vs-Vives comparison
};
