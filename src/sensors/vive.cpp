// Vive position: the course's vive2test.ino as a module, as close to the original as possible.
// Differences: pin 23 (sample used 34), no LED, delay(10) became "run every 10 ms" so the
// rest of loop() keeps going, and it prints x y. Pulse decoding is the course library (vive510.cpp).

#include <Arduino.h>
#include "sensors/vive.h"
#include "sensors/vive510.h"

#define SIGNALPIN1 23 // pin receiving signal from Vive circuit

Vive510 vive1(SIGNALPIN1);

/// Filtered position (0, 0 = no position).
static uint16_t x, y;

uint32_t med3filt(uint32_t a, uint32_t b, uint32_t c) {
  uint32_t middle;
  if ((a <= b) && (a <= c))
    middle = (b <= c) ? b : c;
  else if ((b <= a) && (b <= c))
    middle = (a <= c) ? a : c;
  else    middle = (a <= b) ? a : b;
  return middle;
}

void viveSetup() {
  vive1.begin();
  Serial.println("Vive trackers= started");
}

void viveUpdate() {
  // the sample's delay(10): run once every 10 ms
  static unsigned long lastRun = 0;
  if (millis() - lastRun < 10) return;
  lastRun = millis();

  // ---- sample's loop() ----
  if (vive1.status() == VIVE_RECEIVING) {
    static uint16_t x0, y0, oldx1, oldx2, oldy1, oldy2;
    oldx2 = oldx1; oldy2 = oldy1;
    oldx1 = x0;     oldy1 = y0;

    x0 = vive1.xCoord();
    y0 = vive1.yCoord();
    x = med3filt(x0, oldx1, oldx2);
    y = med3filt(y0, oldy1, oldy2);
    if (x > 8000 || y > 8000 || x< 1000 || y < 1000) {
      x=0; y=0;
    }
  }
  else {
    x=0;
    y=0;
    vive1.sync(5);
  }

  // print position 5x/s (0 0 = no position)
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("x %u  y %u\n", x, y);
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
