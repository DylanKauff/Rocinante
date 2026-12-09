#include "vive.h"

// Middle value of three.
static uint32_t med3(uint32_t a, uint32_t b, uint32_t c) {
  if (a <= b && a <= c) return (b <= c) ? b : c;
  if (b <= a && b <= c) return (a <= c) ? a : c;
  return (a <= b) ? a : b;
}

void Vive::begin() {
  lib.begin();
  Serial.println("Vive trackers= started");
}

void Vive::update() {
  if (millis() - lastRun < 10) return;   // the sample's delay(10)
  lastRun = millis();

  // Blocked (someone in front of the Vive)? The library keeps its last x/y, so a stale reading would look fine.
  // No new sweep for staleMs -> not valid, and re-sync until the light comes back.
  bool fresh = micros() - lib.lastSweepUs() < staleMs * 1000;
  if (lib.status() == VIVE_RECEIVING && fresh) {
    oldx2 = oldx1; oldy2 = oldy1;
    oldx1 = x0;    oldy1 = y0;
    x0 = lib.xCoord();
    y0 = lib.yCoord();
    x = med3(x0, oldx1, oldx2);
    y = med3(y0, oldy1, oldy2);
    if (x > maxCoord || y > maxCoord || x < minCoord || y < minCoord) { x = 0; y = 0; }
  } else {
    x = 0;
    y = 0;
    oldx1 = oldx2 = oldy1 = oldy2 = x0 = y0 = 0;   // start the median fresh when it comes back
    lib.sync(5);
  }

  if (printMs && millis() - lastPrint >= printMs) {
    lastPrint = millis();
    Serial.printf("vive pin %d: x %u  y %u\n", pin, x, y);
  }
}
