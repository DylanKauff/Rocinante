// IR beacon detector: hardware counts the pulses; every 200 ms, pulses / time = frequency -> 25 / 662 / 0 Hz.
// No interrupts.

#include <Arduino.h>
#include "sensors/beacon.h"
#include "sensors/edge_counter.h"

/// Pin wired to the IR circuit's output.
static const int PIN_IR = 19;
/// Count pulses over this long (ms). 200 ms: 25 Hz = 5 pulses, 662 Hz = ~132 pulses.
static const unsigned long WINDOW_MS = 200;

/// Hardware pulse counter on PIN_IR.
static EdgeCounter counter;
/// Latest result: 25, 662, or 0.
static int freq = 0;

void beaconSetup() {
  counter.begin(PIN_IR);
}

void beaconUpdate() {
  static unsigned long windowStart = 0;
  unsigned long elapsed = millis() - windowStart;
  if (elapsed < WINDOW_MS) return;
  windowStart = millis();

  // pulses counted in the window -> frequency (Hz)
  float f = counter.delta() * 1000.0 / elapsed;

  static int counter;
  static int candidate_freq;
  static int last_processed_freq;

  // classify with ranges (real signals are never exact)
  if (f >= 20 && f <= 30) {
    candidate_freq = 25;
  } else if (f >= 600 && f <= 700) {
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
