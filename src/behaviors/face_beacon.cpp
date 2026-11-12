// Face the beacon with ONE IR sensor:
//   SEARCH  spin slowly until the beacon is first seen        -> remember where (angle A)
//   SWEEP   keep spinning until the beacon is lost again       -> remember where (angle B)
//   CENTER  turn back to halfway between A and B                -> facing the beacon
//   DONE
// "Angle" is measured in encoder counts: when spinning left, the right wheel's count
// goes up and the left wheel's goes down, so (right - left) grows as we turn.

#include <Arduino.h>
#include "face_beacon.h"
#include "../motion/drive.h"
#include "../motion/encoder.h"
#include "../beacon.h"

static const float TURN_SPEED = 0;   // counts/s for spinning — set at lab (slow!)

enum State { SEARCH, SWEEP, CENTER, DONE };
static State state = DONE;

static long seenAt = 0;    // angle where the beacon was first seen
static long lostAt = 0;    // angle where it was lost again

// how far we've rotated, in encoder counts (+ = turned left)
static long angle() {
  return encoderCount(RIGHT) - encoderCount(LEFT);
}

static bool seeBeacon() {
  return beaconFrequency() != 0;
}

void faceBeaconStart() {
  state = SEARCH;
}

bool faceBeaconUpdate() {
  switch (state) {
    case SEARCH:
      // TODO (lesson part 2)
      break;

    case SWEEP:
      // TODO
      break;

    case CENTER:
      // TODO
      break;

    case DONE:
      break;
  }
  return state == DONE;
}
