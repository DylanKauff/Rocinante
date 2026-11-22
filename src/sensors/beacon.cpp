// IR beacon detector: an interrupt timestamps each pulse; time between pulses -> 25 / 662 / 0 Hz.

#include <Arduino.h>
#include "sensors/beacon.h"

/// Pin wired to the IR circuit's output.
static const int PIN_IR = 4;
/// No pulse for this long (us) = beacon not visible.
static const unsigned long TIMEOUT_US = 100000;

/// Time between the last two rising edges, in microseconds. Written by the interrupt.
static volatile unsigned long period   = 0;
/// micros() of the most recent rising edge. Written by the interrupt.
static volatile unsigned long lastEdge = 0;
/// Latest result: 25, 662, or 0.
static int freq = 0;

/// Interrupt: runs on every rising edge of the IR signal, records the period.
static void IRAM_ATTR irISR() {
  unsigned long now = micros();
  period   = now - lastEdge;
  lastEdge = now;
}

void beaconSetup() {
  pinMode(PIN_IR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_IR), irISR, RISING);
}

void beaconUpdate() {
  // copy the interrupt's values first so they can't change mid-calculation
  static int counter;
  static int candidate_freq;
  static int last_processed_freq;
  static unsigned long last_processed_edge;

  unsigned long edge = lastEdge;
  unsigned long p    = period;

  // no pulse for a while -> beacon not visible
  if (micros() - edge > TIMEOUT_US) {
    freq = 0;
    return;
  }

  // same pulse as last call -> nothing new to count
  if (edge == last_processed_edge) {
    return;
  }
  last_processed_edge = edge;

  // period (us) -> frequency (Hz)
  float f = 1 / (p / 1e6);
  // classify with ranges (real signals are never exact)
  if (f > 15 && f < 35) {
    candidate_freq = 25;
  } else if (f > 550 && f < 750) {
    candidate_freq = 662;
  } else {
    candidate_freq = 0;  // unrecognized = noise
  }
  if (candidate_freq == last_processed_freq) {
    counter += 1;
  } else {
    counter = 1;
  }
  if (counter >= 3) {
    freq    = candidate_freq;
    counter = 0;
  }
  last_processed_freq = candidate_freq;
}

int beaconFrequency() {
  return freq;
}
