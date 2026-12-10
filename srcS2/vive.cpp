#include "vive.h"
#include "tof_link.h"

void Vive::update() {
  uint16_t rx, ry;
  uint32_t seq;
  unsigned long ms;
  viveFromC3(left, rx, ry, seq, ms);

  bool fresh = ms != 0 && millis() - ms < staleMs;
  if (!fresh || rx == 0 || ry == 0) {   // no message lately, or the C3 says this Vive sees no light
    x = 0;
    y = 0;
    histCount = 0;   // start fresh when the light comes back
  } else if (seq != lastSeq) {          // a new reading
    lastSeq = seq;
    newCount++;
    bool inRange = rx >= minCoord && rx <= maxCoord && ry >= minCoord && ry <= maxCoord;
    if (inRange) {   // out of range = glitch: skip it, keep the last result
      histX[histNext] = rx;
      histY[histNext] = ry;
      histNext = (histNext + 1) % N;
      if (histCount < N) histCount++;
      average();
    }
  }

  if (printMs && millis() - lastPrint >= printMs) {
    Serial.printf("vive %s: x %u  y %u  | readings/s %lu\n", left ? "left " : "right", x, y,
                  (unsigned long)(newCount * 1000 / (millis() - lastPrint)));
    lastPrint = millis();
    newCount = 0;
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
