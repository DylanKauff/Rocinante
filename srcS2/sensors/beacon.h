// IR beacon: Beacon (25 / 662 Hz / not seen) + EdgeCounter (hardware pulse counter it reads).
#pragma once
#include <Arduino.h>
#include "driver/pulse_cnt.h"

const int LOW_GOAL_HZ  = 25;    ///< beacon.freq when the elevated low goal is live.
const int RAMP_GOAL_HZ = 662;   ///< beacon.freq when the ramp-top goal is live.

// ESP32 hardware pulse counter (PCNT): counts rising edges by itself, no interrupts. Used by the Beacon.
struct EdgeCounter {
  pcnt_unit_handle_t unit = nullptr;
  int last = 0;

  bool begin(int pin);   // start counting rising edges (pulses under 10 us ignored); false = setup failed
  long delta();          // rising edges since the last call
};

// IR beacon: pulses per window -> Hz -> LOW_GOAL_HZ, RAMP_GOAL_HZ, or 0 (not seen),
// after `confirm` same readings in a row.
struct Beacon {
  int pin;                  ///< IR detector pin.
  unsigned long windowMs;   ///< Count pulses over this window (ms).
  float lo25, hi25;         ///< Hz range read as 25.
  float lo662, hi662;       ///< Hz range read as 662.
  int confirm;              ///< Same readings in a row before the output changes.

  int freq = 0;   // result: LOW_GOAL_HZ, RAMP_GOAL_HZ, or 0 (not seen)

  EdgeCounter counter;
  unsigned long windowStart = 0;
  int candidate = 0, last = 0, inARow = 0;

  void begin();
  void update();   // every loop(): classify each window
};
