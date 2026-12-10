// One Vive position. The Vive circuits are wired to the C3 board now: it decodes them (lib/vive510) and sends
// both raw readings over ESP-NOW 50 times a second (see tof_link.h). This takes each NEW reading, keeps the
// last 5, throws out the one farthest from the others (the outlier), and reports the average of the 4 left.
// Out of minCoord..maxCoord = a glitch, skipped.
// The C3 says "no light" (0), or no message for staleMs = not valid (x = y = 0) until good readings come back.
#pragma once
#include <Arduino.h>

struct Vive {
  bool left;               ///< true = the back-left Vive (C3 pin 0), false = back-right (C3 pin 1).
  uint16_t minCoord;       ///< Lowest valid x/y (smaller = glitch, skipped).
  uint16_t maxCoord;       ///< Highest valid x/y (larger = glitch, skipped).
  unsigned long printMs;   ///< Print "x .. y .." to serial every printMs (ms). 0 = off.
  unsigned long staleMs = 100;   ///< No message from the C3 for this long (ms) = not valid. (they come every 20 ms)

  uint16_t x = 0, y = 0;   // result: filtered position (raw Vive units), 0 = not valid

  static const int N = 5;                  // readings kept
  uint16_t histX[N], histY[N];             // the last N readings
  int histCount = 0, histNext = 0;         // how many are filled, where the next one goes
  uint32_t lastSeq = 0;                    // number of the last message used
  unsigned long lastPrint = 0;
  int newCount = 0;                        // new readings since the last print (serial: readings/s)

  void begin() {}
  void update();   // every loop(), after tof.update(): use the C3's newest reading if it's new
  bool valid() { return x != 0 && y != 0; }
  void average();  // x, y = average of the last N readings without the biggest outlier
};
