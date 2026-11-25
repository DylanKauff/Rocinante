// Top Hat over I2C: send packets-since-last-send, then request 1 byte of health.

#include <Arduino.h>
#include <Wire.h>
#include "comms/tophat.h"
#include "debug_log.h"

/// I2C data pin (ESP32 default).
static const int PIN_SDA = 27;
/// I2C clock pin (ESP32 default).
static const int PIN_SCL = 14;
/// I2C speed (Hz). The Top Hat wants it slow.
static const uint32_t I2C_FREQ = 40000;
/// Every Top Hat answers at this address.
static const uint8_t TOPHAT_ADDR = 0x28;
/// How often to talk to the Top Hat (ms) -> 2 Hz.
static const unsigned long PERIOD_MS = 500;

/// WiFi packets used since the last send.
static uint8_t packets = 0;
/// Last health the Top Hat reported.
static uint8_t health = 100;
/// millis() of the last send.
static unsigned long lastSend = 0;

/// Send one byte (the packet count) to the Top Hat.
static void tophatSend(uint8_t data) {
  Wire.beginTransmission(TOPHAT_ADDR);
  Wire.write(data);
  uint8_t err = Wire.endTransmission();   // this is what actually puts bytes on the bus
  if (err != 0) LOG("tophat: send failed (I2C error %d)", err);
}

/// Ask the Top Hat for 1 byte of health. Keeps the old value if it doesn't answer.
static uint8_t tophatReceive() {
  uint8_t n = Wire.requestFrom(TOPHAT_ADDR, (uint8_t)1);
  if (n > 0 && Wire.available()) {
    return Wire.read();
  }
  LOG("tophat: no reply to read");
  return health;
}

void tophatSetup() {
  Wire.begin(PIN_SDA, PIN_SCL, I2C_FREQ);
}

void tophatCountPacket() {
  if (packets < 255) packets++;   // uint8_t: stop at 255 instead of wrapping to 0
}

void tophatUpdate() {
  if (millis() - lastSend < PERIOD_MS) return;
  lastSend = millis();

  tophatSend(packets);
  packets = 0;                    // only report packets since the last send
  health = tophatReceive();

  LOG("tophat: health %d%s", health, health == 0 ? "  (DEAD)" : "");
}

uint8_t tophatHealth() {
  return health;
}

bool tophatAlive() {
  return health > 0;
}
