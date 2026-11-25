// Edge counter: the ESP32's hardware pulse counter (PCNT) counts rising edges on a pin by itself.
// No interrupts: you just ask "how many edges since last time?"
#pragma once
#include "driver/pulse_cnt.h"

class EdgeCounter {
public:
  /// Start counting rising edges on `pin`. Pulses shorter than ~10 us are ignored (glitch filter).
  /// Returns false if the hardware couldn't be set up.
  bool begin(int pin);

  /// Rising edges since the last call.
  long delta();

private:
  pcnt_unit_handle_t unit = nullptr;
  int last = 0;
};
