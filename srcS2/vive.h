// Vive position: the course's vive2test.ino as a struct (decoding = course library lib/vive510).
// Every 10 ms: take a new reading, keep the last 5, throw out the one farthest from the others (the outlier),
// and report the average of the 4 left. Out of minCoord..maxCoord = a glitch, skipped.
// No new sweep for staleMs (someone blocking the Vive) = not valid (x = y = 0) until the light comes back.
#pragma once
#include <Arduino.h>
#include "vive510.h"

struct Vive {
  int pin;                 ///< Vive photodiode circuit pin.
  uint16_t minCoord;       ///< Lowest valid x/y (smaller = glitch, skipped).
  uint16_t maxCoord;       ///< Highest valid x/y (larger = glitch, skipped).
  unsigned long printMs;   ///< Print "x .. y .." to serial every printMs (ms). 0 = off.
  unsigned long staleMs = 50;   ///< No new sweep for this long (ms) = blocked, not valid. (sweeps come every ~8 ms)

  uint16_t x = 0, y = 0;   // result: filtered position (raw Vive units), 0 = not valid

  Vive510 lib{pin};
  static const int N = 5;                  // readings kept
  uint16_t histX[N], histY[N];             // the last N readings
  int histCount = 0, histNext = 0;         // how many are filled, where the next one goes
  unsigned long lastRun = 0, lastPrint = 0;
  uint32_t lastEdges = 0;                  // DIAGNOSTIC: interrupts at the last print

  void begin();
  void update();   // every loop(): read + filter every 10 ms (re-syncs if lost, blocks ~50 ms)
  bool valid() { return x != 0 && y != 0; }
  void average();  // x, y = average of the last N readings without the biggest outlier
};
