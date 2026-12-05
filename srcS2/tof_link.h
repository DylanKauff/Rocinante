// ToF distances from the C3 board, sent wirelessly over ESP-NOW (no wires between the boards).
// The C3 broadcasts left, front, right (mm) ~10 times a second; this receives them.
#pragma once
#include <Arduino.h>

/// One message from the C3. Must match TofPacket in srcC3/main.cpp exactly.
struct TofPacket {
  uint16_t left, front, right;   // mm, 0 = nothing seen
};

struct TofLink {
  unsigned long timeoutMs;   ///< No message for this long = distances unknown (fresh() false).

  uint16_t left = 0, front = 0, right = 0;   // result: mm, 0 = nothing seen
  unsigned long lastMs = 0;                  // millis() of the newest message

  void begin();     // once in setup(), AFTER web.begin() (ESP-NOW needs WiFi on)
  void update();    // every loop(): copy in the newest message
  bool fresh() { return lastMs != 0 && millis() - lastMs < timeoutMs; }
};
