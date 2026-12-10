#include "vive.h"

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
    uint16_t rx = lib.xCoord(), ry = lib.yCoord();
    bool inRange = rx >= minCoord && rx <= maxCoord && ry >= minCoord && ry <= maxCoord;
    if (inRange) {   // out of range = glitch: skip it, keep the last result
      histX[histNext] = rx;
      histY[histNext] = ry;
      histNext = (histNext + 1) % N;
      if (histCount < N) histCount++;
      average();
    }
  } else {
    x = 0;
    y = 0;
    histCount = 0;   // start fresh when the light comes back
    lib.sync(5);
  }

  if (printMs && millis() - lastPrint >= printMs) {
    lastPrint = millis();
    uint32_t e = lib.edges();   // DIAGNOSTIC: interrupts per second (normal: ~1000-2000)
    Serial.printf("vive pin %d: x %u  y %u  | interrupts/s %lu\n", pin, x, y,
                  (unsigned long)((e - lastEdges) * 1000 / printMs));
    lastEdges = e;
  }
}

void Vive::average() {
  if (histCount < N) {   // not N readings yet since (re)starting: not valid
    x = 0;
    y = 0;
    return;
  }
  // average of all N
  float mx = 0, my = 0;
  for (int i = 0; i < N; i++) { mx += histX[i]; my += histY[i]; }
  mx /= N;
  my /= N;
  // the outlier = the reading farthest from that average
  int worst = 0;
  float worstDist = -1;
  for (int i = 0; i < N; i++) {
    float d = hypot(histX[i] - mx, histY[i] - my);
    if (d > worstDist) { worstDist = d; worst = i; }
  }
  // average of the other N-1
  float sx = 0, sy = 0;
  for (int i = 0; i < N; i++) {
    if (i == worst) continue;
    sx += histX[i];
    sy += histY[i];
  }
  x = (uint16_t)lround(sx / (N - 1));
  y = (uint16_t)lround(sy / (N - 1));
}
