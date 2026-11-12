// Face the beacon using the IR sensor on a servo (IR pan servo), lighthouse style:
//   SCAN        robot still; the servo sweeps SMOOTHLY back and forth (like a lighthouse).
//               While sweeping, record the FIRST and LAST angle where the beacon is seen.
//               When the beacon drops out of view (or we hit the end of travel), the
//               window is complete.
//   (aim)       beacon bearing = middle of that window (minus a lag correction)
//               -> point the servo at it.
//   TURN_ROBOT  spin the robot by (bearing - irPanCenter()) degrees using encoder counts,
//               then re-center the servo.
//   DONE
// Robot rotation is measured with angle() = right count - left count (grows when turning left).

#include <Arduino.h>
#include "behaviors/face_beacon.h"
#include "sensors/ir_pan_servo.h"
#include "sensors/beacon.h"
#include "drivetrain/diff_drive.h"
#include "drivetrain/encoder.h"

// ---- tuning (set at lab) ----
static const float SWEEP_DEG_PER_S = 60;   // lighthouse speed (slower = more accurate)
static const float LAG_COMP_DEG    = 0;    // detection + servo lag, in degrees (see lesson)
static const float TURN_SPEED      = 0;    // counts/s for spinning the robot (slow)
static const float COUNTS_PER_DEG  = 0;    // angle() counts per degree of robot rotation

enum State { SCAN, TURN_ROBOT, DONE };
static State state = DONE;

static float sweepPos = 0;             // where the lighthouse is pointing (degrees, decimal)
static int   sweepDir = 1;             // +1 = sweeping toward higher angles, -1 = toward lower
static unsigned long lastUpdate = 0;   // millis() of the last sweep step
static int firstSeen = -1;             // first angle the beacon was seen (-1 = not yet)
static int lastSeen  = -1;             // last angle the beacon was seen

static int  beaconBearing = 0;         // servo angle that pointed at the beacon when the turn began
static long turnStart = 0;             // angle() when the turn began
static bool turnLeft = true;           // which way the robot is turning

// how far the robot has rotated, in encoder counts (+ = turned left)
static long angle() {
  return encoderCount(RIGHT) - encoderCount(LEFT);
}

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
      // how much time passed since last loop (seconds)
      unsigned long now = millis();
      float dt = (now - lastUpdate) / 1000.0;
      lastUpdate = now;

      // STEP A: move the lighthouse a little (speed x direction x time)
      sweepPos += SWEEP_DEG_PER_S * sweepDir * dt;
      sweepPos = constrain(sweepPos, 0, irPanRange());
      irPanSetAngle((int)sweepPos);

      // STEP B: is the beacon in view right now? grow the window
      if (seeBeacon()) {
        if (firstSeen < 0) firstSeen = int(irPanAngle());
        lastSeen = int(irPanAngle());
      }

      // STEP C: is the window complete?
      //   we HAVE seen it (firstSeen >= 0) AND (it's out of view now OR we hit the end)
      bool atEnd = (sweepPos <= 0) || (sweepPos >= irPanRange());
      bool windowDone = (firstSeen >= 0) && (!seeBeacon() || atEnd);

      if (windowDone) {
        // STEP D: middle of the window, corrected for lag in the sweep direction
        int bearing = (firstSeen + lastSeen) / 2;
        bearing -= (int)(sweepDir * LAG_COMP_DEG);
        irPanSetAngle(bearing);

        // STEP E: how far must the ROBOT turn so its front faces that way? (+ = left)
        float turnDeg = bearing - irPanCenter();
        beaconBearing = bearing;
        turnStart = angle();
        turnLeft = (turnDeg > 0);
        state = TURN_ROBOT;
        break;
      }

      // STEP F: reached the end without finding it? turn the lighthouse around
      if (atEnd) {
        sweepDir = -1 * sweepDir;
      }
      break;
    }

    case TURN_ROBOT: {
      // Robot spins toward the beacon while the servo counter-rotates to keep looking at it.
      // When the servo is back at center, the robot's front faces the beacon.

      // STEP G1: how many degrees has the ROBOT turned since the turn began? (+ = left)
      float turnedDeg = (angle() - turnStart) / COUNTS_PER_DEG;

      // STEP G2: keep the sensor on the beacon: robot turned left -> servo swings right
      float servoAim = beaconBearing - turnedDeg;
      irPanSetAngle((int)servoAim);

      // STEP G3: done when the servo has come back to center
      bool reached;
      if (turnLeft) {
        diffDriveSet(0, TURN_SPEED);
        reached = fabs(servoAim - irPanCenter()) <= 1;
      } else {
        diffDriveSet(0, -TURN_SPEED);
        reached = fabs(servoAim - irPanCenter()) <= 1;
      }

      // self-check: "sees" should stay 1 the whole turn. If it drops to 0, the angle
      // math or COUNTS_PER_DEG is off.
      Serial.printf("turned %.1f deg | servo %.1f | sees %d\n", turnedDeg, servoAim, seeBeacon());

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
