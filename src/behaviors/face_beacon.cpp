// Face-beacon: servo sweeps like a lighthouse to find the beacon, then the robot turns
// toward it while the servo counter-rotates to keep watching, until the servo is centered.

#include <Arduino.h>
#include "behaviors/face_beacon.h"
#include "sensors/ir_pan.h"
#include "sensors/beacon.h"
#include "drivetrain/diff_drive.h"
#include "drivetrain/encoder.h"
#include "debug_log.h"

// ---- tuning (set at lab) ----

/// Lighthouse sweep speed in degrees/s (slower = more accurate).
static const float SWEEP_DEG_PER_S = 60;
/// Degrees the reading lags behind the sweep (detection + servo delay).
static const float LAG_COMP_DEG    = 0;
/// Robot spin speed in counts/s while turning to face the beacon (keep slow).
static const float TURN_SPEED      = 0;
/// angle() counts per degree of robot rotation (spin 360°, divide counts by 360).
static const float COUNTS_PER_DEG  = 0;

/// Steps of this behavior.
enum State {
  /// Robot still, servo sweeping to find the beacon.
  SCAN,
  /// Robot turning toward the beacon, servo tracking it.
  TURN_ROBOT,
  /// Facing the beacon (or not started).
  DONE
};
/// Current step.
static State state = DONE;

/// Where the lighthouse points right now (degrees, decimal for smooth motion).
static float sweepPos = 0;
/// Sweep direction: +1 toward higher angles, -1 toward lower.
static int   sweepDir = 1;
/// millis() of the last sweep step.
static unsigned long lastUpdate = 0;
/// First servo angle the beacon was seen at (-1 = not seen yet).
static int firstSeen = -1;
/// Most recent servo angle the beacon was seen at.
static int lastSeen  = -1;

/// Servo angle pointing at the beacon when the turn began.
static int  beaconBearing = 0;
/// angle() when the turn began.
static long turnStart = 0;
/// true = robot is turning left, false = right.
static bool turnLeft = true;

/// How far the robot has rotated since power-on, in encoder counts (+ = left).
static long angle() {
  return encoderCount(RIGHT) - encoderCount(LEFT);
}

/// true if the IR sensor currently sees the beacon.
static bool seeBeacon() {
  return beaconFrequency() != 0;
}

void faceBeaconStart() {
  diffDriveStop();
  sweepPos = irPanAngle();   // start from wherever the servo is (no sudden jump)
  sweepDir = 1;
  firstSeen = -1;
  lastSeen  = -1;
  lastUpdate = millis();
  state = SCAN;
}

bool faceBeaconUpdate() {
  switch (state) {

    case SCAN: {
      // time since last loop (seconds)
      unsigned long now = millis();
      float dt = (now - lastUpdate) / 1000.0;
      lastUpdate = now;

      // move the lighthouse a little (speed x direction x time)
      sweepPos += SWEEP_DEG_PER_S * sweepDir * dt;
      sweepPos = constrain(sweepPos, 0, irPanRange());
      irPanSetAngle((int)sweepPos);

      // beacon in view? grow the window
      if (seeBeacon()) {
        if (firstSeen < 0) firstSeen = int(irPanAngle());
        lastSeen = int(irPanAngle());
      }

      // window complete = seen it AND (lost it OR hit the end)
      bool atEnd = (sweepPos <= 0) || (sweepPos >= irPanRange());
      bool windowDone = (firstSeen >= 0) && (!seeBeacon() || atEnd);

      if (windowDone) {
        // middle of the window, corrected for lag in the sweep direction
        int bearing = (firstSeen + lastSeen) / 2;
        bearing -= (int)(sweepDir * LAG_COMP_DEG);
        irPanSetAngle(bearing);

        // how far the ROBOT must turn to face it (+ = left)
        float turnDeg = bearing - irPanCenter();
        beaconBearing = bearing;
        turnStart = angle();
        turnLeft = (turnDeg > 0);
        state = TURN_ROBOT;
        break;
      }

      // hit the end without finding it -> turn the lighthouse around
      if (atEnd) {
        sweepDir = -1 * sweepDir;
      }
      break;
    }

    case TURN_ROBOT: {
      // degrees the robot has turned since the turn began (+ = left)
      float turnedDeg = (angle() - turnStart) / COUNTS_PER_DEG;

      // keep the sensor on the beacon: robot turns left -> servo swings right
      float servoAim = beaconBearing - turnedDeg;
      irPanSetAngle((int)servoAim);

      // done when the servo is back at center
      bool reached;
      if (turnLeft) {
        diffDriveSet(0, TURN_SPEED);
        reached = fabs(servoAim - irPanCenter()) <= 1;
      } else {
        diffDriveSet(0, -TURN_SPEED);
        reached = fabs(servoAim - irPanCenter()) <= 1;
      }

      // self-check: "sees" should stay 1 the whole turn (needs -D DEBUG)
      LOG_EVERY(100, "turned %.1f deg | servo %.1f | sees %d", turnedDeg, servoAim, seeBeacon());

      if (reached) {
        diffDriveStop();
        irPanSetAngle(irPanCenter());   // robot faces the beacon, sensor looks straight ahead
        state = DONE;
      }
      break;
    }

    case DONE:
      break;
  }
  return state == DONE;
}
