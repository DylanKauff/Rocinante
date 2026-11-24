// Vive position, from the course's vive2test sample: read every 10 ms, median-of-3 filter, range check.
// The low-level pulse decoding lives in vive510.cpp (course library, don't edit).

#include <Arduino.h>
#include "sensors/vive.h"
#include "sensors/vive510.h"

/// Pin wired to the Vive photodiode circuit's output.
static const int PIN_VIVE = 23;
/// How often to take a reading (ms). Same as the sample's delay(10).
static const unsigned long READ_MS = 10;
/// When the signal is lost, try to re-sync at most this often (ms). Each try blocks the loop ~50 ms.
static const unsigned long SYNC_MS = 250;
/// Readings outside MIN..MAX are junk.
static const uint16_t MIN_COORD = 1000;
static const uint16_t MAX_COORD = 8000;

/// Course library object that decodes the sweeps.
static Vive510 vive(PIN_VIVE);

/// Filtered position (0, 0 = not valid).
static uint16_t x = 0;
static uint16_t y = 0;

/// Middle value of three: one bad reading can't get through.
static uint16_t med3(uint16_t a, uint16_t b, uint16_t c) {
  if ((a <= b) && (a <= c)) return (b <= c) ? b : c;
  if ((b <= a) && (b <= c)) return (a <= c) ? a : c;
  return (a <= b) ? a : b;
}

void viveSetup() {
  vive.begin();
}

void viveUpdate() {
  static unsigned long lastRead = 0;
  static unsigned long lastSync = 0;
  // last 3 raw readings (newest first)
  static uint16_t x0, x1, x2, y0, y1, y2;

  if (vive.status() == VIVE_RECEIVING) {
    if (millis() - lastRead < READ_MS) return;
    lastRead = millis();

    x2 = x1;  y2 = y1;
    x1 = x0;  y1 = y0;
    x0 = vive.xCoord();
    y0 = vive.yCoord();

    x = med3(x0, x1, x2);
    y = med3(y0, y1, y2);
    if (x > MAX_COORD || y > MAX_COORD || x < MIN_COORD || y < MIN_COORD) {
      x = 0;
      y = 0;
    }
  } else {
    x = 0;
    y = 0;
    if (millis() - lastSync >= SYNC_MS) {
      lastSync = millis();
      vive.sync(5);   // blocks ~50 ms while it counts pulses
    }
  }
}

bool viveValid() {
  return x != 0 && y != 0;
}

uint16_t viveX() {
  return x;
}

uint16_t viveY() {
  return y;
}
