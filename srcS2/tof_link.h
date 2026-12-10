// ToF distances AND the two Vives from the C3 board, sent wirelessly over ESP-NOW (no wires between the boards).
// The C3 broadcasts left, front, right (mm) ~10 times a second, and both Vives' raw x / y 50 times a second.
// The two kinds of message are told apart by their size.
#pragma once
#include <Arduino.h>

/// One message from the C3. Must match TofPacket in srcC3/main.cpp exactly.
struct TofPacket {
  uint16_t left, front, right;   // mm, 0 = nothing seen
};

/// Both Vives' raw readings from the C3. Must match VivePacket in srcC3/main.cpp exactly.
struct VivePacket {
  uint32_t seq;                            // counts up by 1 every message (new reading?)
  uint16_t leftX, leftY, rightX, rightY;   // raw Vive units, 0 = that Vive sees no light
};

/// The newest Vive reading from the C3 (back-left Vive if `left`, else back-right).
/// seq = that message's number, ms = millis() it arrived (0 = never).
void viveFromC3(bool left, uint16_t& x, uint16_t& y, uint32_t& seq, unsigned long& ms);

struct TofLink {
  unsigned long timeoutMs;   ///< No message for this long = distances unknown (fresh() false).

  uint16_t left = 0, front = 0, right = 0;   // result: mm, 0 = nothing seen
  unsigned long lastMs = 0;                  // millis() of the newest message

  void begin();     // once in setup(), AFTER web.begin() (ESP-NOW needs WiFi on)
  void update();    // every loop(): copy in the newest message
  bool fresh() { return lastMs != 0 && millis() - lastMs < timeoutMs; }
};
