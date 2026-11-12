// Detects the IR beacon frequency: 25 Hz vs 662 Hz (4.2.4).
// An interrupt timestamps every rising edge from the IR circuit; beaconUpdate()
// turns the time between edges (the period) into a frequency and classifies it.

#include <Arduino.h>
#include "beacon.h"

static const int PIN_IR = -1;                    // output of your Lab 2 IR circuit
static const unsigned long TIMEOUT_US = 100000;  // no edge for 100 ms -> no beacon

static volatile unsigned long period   = 0;     // us between the last two rising edges
static volatile unsigned long lastEdge = 0;     // micros() of the last rising edge
static int freq = 0;                            // 25, 662, or 0

// runs on every rising edge of the IR signal
static void IRAM_ATTR irISR() {
  // TODO (lesson step 1)
}

void beaconSetup() {
  // TODO (lesson step 2)
}

void beaconUpdate() {
  // TODO (lesson step 3)
}

int beaconFrequency() {
  return freq;
}
