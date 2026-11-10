// Detects the IR beacon frequency: 25 Hz vs 662 Hz (4.2.4).
// TODO:
//  - Interrupt on rising edge of the IR circuit output; store micros() between edges as period.
//  - beaconUpdate(): freq = 1e6 / period -> classify 25 / 662; 0 if no edge for ~100 ms.
//  - Show result on PIN_LED and/or the webpage.

#include <Arduino.h>
#include "beacon.h"

static const int PIN_IR  = -1;
static const int PIN_LED = -1;

static volatile unsigned long period  = 0;   // us between rising edges
static volatile unsigned long lastEdge = 0;
static int freq = 0;

void beaconSetup() {
  // TODO
}

void beaconUpdate() {
  // TODO
}

int beaconFrequency() {
  return freq;
}
