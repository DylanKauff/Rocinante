// Top Hat over I2C: every periodMs, report WiFi packets used and read back health.
#pragma once
#include <Arduino.h>

struct TopHat {
  int sda;                  ///< I2C data pin.
  int scl;                  ///< I2C clock pin.
  uint32_t i2cHz;           ///< I2C speed (Hz).
  uint8_t address;          ///< Top Hat I2C address.
  unsigned long periodMs;   ///< Report packets / read health every periodMs (ms).

  uint8_t health = 100;   // result: last health (100 until the first reply)

  uint8_t packets = 0;
  unsigned long lastSend = 0;

  void begin();
  void update();                                         // every loop(): report + read every periodMs
  void countPacket() { if (packets < 255) packets++; }   // called by every web request
  bool alive() { return health > 0; }                    // false at 0 health: must not move
};
