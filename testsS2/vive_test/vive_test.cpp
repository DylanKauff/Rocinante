// Vive test: is x/y getting mixed up, and why? Stand the robot under the Vive, still.
//   pio run -e s2_vive_test -t upload -t monitor
// OUT OF DATE: the Vives are wired to the C3 (GPIO 0, 1) now, so this reads nothing on the robot board. To check the
// Vives, use the C3 program's serial. To use this test, move the Vive signal wires back to robot pins 22 and 23.
// Repeats 2 phases on both Vive pins (22 = back-left, 23 = back-right):
//   1. SYNC WIDTHS (2 s): our own interrupt times every sync flash and counts how long they are (us).
//      The library (lib/vive510) labels the next sweep x (K) or y (J) from this width, using bands.
//      A width sitting on a band edge gets the wrong label -> that sweep is stored as the wrong axis.
//   2. POSITIONS (3 s): the real library, prints x y of both Vives. Still robot -> numbers should not jump.
// The robot program also runs WiFi, which can delay interrupts a little more than here.
#include <Arduino.h>
#include "vive510.h"

const int PINS[2] = {22, 23};
const char* NAMES[2] = {"LEFT  (22)", "RIGHT (23)"};

// ---------- phase 1: our own sync-width counter ----------
volatile uint32_t riseUs[2];
volatile uint32_t widthCount[2][200];   // widthCount[pin][width in us]
// raw pulse log: the first LOG pulses on each pin (rise time, width) to see the order of flashes and sweeps
const int LOG = 24;
volatile uint32_t logRise[2][LOG], logWidth[2][LOG];
volatile int logN[2];

void IRAM_ATTR edgeISR(void* arg) {
  int i = (int)arg - 1;   // arg is 1 or 2 (the core skips the argument if it's 0)
  uint32_t now = micros();
  if (digitalRead(PINS[i]) == HIGH) {
    riseUs[i] = now;
  } else {
    uint32_t w = now - riseUs[i];
    if (w > 50 && w < 200) widthCount[i][w]++;   // > 50 us = a sync flash (sweeps are shorter)
    if (logN[i] < LOG) { logRise[i][logN[i]] = riseUs[i]; logWidth[i][logN[i]] = w; logN[i]++; }
  }
}

// The library's label for this width (same math as syncStep() in lib/vive510/vive510.cpp): J = y next, K = x next.
char libraryLabel(int w) {
  if (w > 140) return '-';   // library throws it away
  int step = (w * 10 <= 665) ? 0 : (w * 10 - 665 + 52) / 105;
  return (step % 2 == 0) ? 'J' : 'K';
}

void measureWidths() {
  memset((void*)widthCount, 0, sizeof(widthCount));
  logN[0] = logN[1] = 0;
  for (int i = 0; i < 2; i++) attachInterruptArg(digitalPinToInterrupt(PINS[i]), edgeISR, (void*)(i + 1), CHANGE);
  delay(2000);
  for (int i = 0; i < 2; i++) detachInterrupt(digitalPinToInterrupt(PINS[i]));

  Serial.println("\n--- SYNC WIDTHS (2 s)  width(us) x count [library label J=y K=x] ---");
  for (int i = 0; i < 2; i++) {
    Serial.printf("%s:", NAMES[i]);
    uint32_t total = 0;
    for (int w = 51; w < 200; w++) {
      if (widthCount[i][w] < 3) continue;   // skip 1-2 stray hits
      Serial.printf("  %du x%lu[%c]", w, (unsigned long)widthCount[i][w], libraryLabel(w));
      total += widthCount[i][w];
    }
    Serial.printf("   (total %lu)\n", (unsigned long)total);
  }
  // raw pulses: time since the previous pulse's fall -> width. Flash = width > 50 (J/K), sweep = short.
  for (int i = 0; i < 2; i++) {
    Serial.printf("%s pulses (gap us -> width us):", NAMES[i]);
    for (int k = 1; k < logN[i]; k++) {
      uint32_t gap = logRise[i][k] - (logRise[i][k - 1] + logWidth[i][k - 1]);
      uint32_t w = logWidth[i][k];
      if (w > 50) Serial.printf("  | %lu->%lu%c", (unsigned long)gap, (unsigned long)w, libraryLabel(w));
      else Serial.printf("  %lu->%lu", (unsigned long)gap, (unsigned long)w);
    }
    Serial.println();
  }
}

// ---------- phase 2: the real library ----------
Vive510 vive[2] = {Vive510(PINS[0]), Vive510(PINS[1])};

void readPositions() {
  Serial.println("--- POSITIONS (3 s)  library x y, every 100 ms ---");
  for (int i = 0; i < 2; i++) vive[i].begin();
  unsigned long start = millis();
  while (millis() - start < 3000) {
    for (int i = 0; i < 2; i++)
      if (vive[i].status() != VIVE_RECEIVING) vive[i].sync(5);
    Serial.printf("L x %4u y %4u %s   |   R x %4u y %4u %s\n", vive[0].xCoord(), vive[0].yCoord(),
                  vive[0].status() == VIVE_RECEIVING ? "  " : "--", vive[1].xCoord(), vive[1].yCoord(),
                  vive[1].status() == VIVE_RECEIVING ? "  " : "--");
    delay(100);
  }
  for (int i = 0; i < 2; i++) vive[i].stop();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  for (int i = 0; i < 2; i++) pinMode(PINS[i], INPUT);
  Serial.println("\nVive test: sync widths + positions, repeating. Keep the robot still under the Vive.");
}

void loop() {
  measureWidths();
  readPositions();
}
