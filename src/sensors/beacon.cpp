// Detects the IR beacon frequency: 25 Hz vs 662 Hz (4.2.4).
// An interrupt timestamps every rising edge from the IR circuit; beaconUpdate()
// turns the time between edges (the period) into a frequency and classifies it.

#include <Arduino.h>
#include "sensors/beacon.h"

static const int PIN_IR = 10;                    // output of your Lab 2 IR circuit (docs/hardware.md)
static const unsigned long TIMEOUT_US = 100000;  // no edge for 100 ms -> no beacon

static volatile unsigned long period   = 0;     // us between the last two rising edges
static volatile unsigned long lastEdge = 0;     // micros() of the last rising edge
static int freq = 0;                            // 25, 662, or 0

// runs on every rising edge of the IR signal
static void IRAM_ATTR irISR() {
  unsigned long now = micros();
  period = now - lastEdge;
  lastEdge = now;
}

void beaconSetup() {
  pinMode(PIN_IR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_IR), irISR, RISING);
}

void beaconUpdate() {
  // 1. copy the ISR's values into normal variables first
  //    (the ISR could change them halfway through our math otherwise)
  unsigned long last = lastEdge;
  unsigned long p = period;

  // 2. no edge for a long time? beacon not visible.
  if (micros() - last > TIMEOUT_US) {
    freq = 0;
    return;               // "return" = leave the function right now
  }

  // 3. period -> frequency
  float f = 1 / (p / 1e6);

  // 4. classify (real signals are never exactly 25.000 or 662.000, so use ranges)
  if (f > 15 && f < 40) {
    freq = 25;
  } else if (f > 500 && f < 850) {
    freq = 662;
  } else {
    freq = 0;             // some frequency we don't recognize (noise)
  }
}

int beaconFrequency() {
  return freq;
}
