// Vive position: the course's vive2test.ino as a struct (decoding = course library lib/vive510).
// Every 10 ms: median of 3, keep minCoord..maxCoord (else 0), print "x .. y .." every printMs.
#pragma once
#include <Arduino.h>
#include "vive510.h"

struct Vive {
  int pin;                 ///< Vive photodiode circuit pin.
  uint16_t minCoord;       ///< Lowest valid x/y (smaller = 0, not valid).
  uint16_t maxCoord;       ///< Highest valid x/y (larger = 0, not valid).
  unsigned long printMs;   ///< Print "x .. y .." to serial every printMs (ms). 0 = off.
  unsigned long staleMs = 50;   ///< No new sweep for this long (ms) = blocked, not valid. (sweeps come every ~8 ms)

  uint16_t x = 0, y = 0;   // result: filtered position (raw Vive units), 0 = not valid

  Vive510 lib{pin};
  uint16_t x0 = 0, y0 = 0, oldx1 = 0, oldx2 = 0, oldy1 = 0, oldy2 = 0;
  unsigned long lastRun = 0, lastPrint = 0;

  void begin();
  void update();   // every loop(): read + filter every 10 ms (re-syncs if lost, blocks ~50 ms)
  bool valid() { return x != 0 && y != 0; }
};
