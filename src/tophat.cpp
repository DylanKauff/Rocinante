#include "tophat.h"
#include <Wire.h>
#include "pins.h"

static const uint8_t  TOPHAT_ADDR = 0x28;   // default address of every top hat
static const uint32_t I2C_FREQ    = 40000;  // 40 kHz

static uint8_t health = 100;

void tophatSetup() {
  Wire.begin(PIN_SDA, PIN_SCL, I2C_FREQ);
}

void tophatSend(uint8_t data) {
  Wire.beginTransmission(TOPHAT_ADDR);
  Wire.write(data);
  uint8_t err = Wire.endTransmission();     // bytes actually go out here
  if (err != 0) {
    Serial.printf("tophat send error %u\n", err);
  }
}

uint8_t tophatReceive() {
  uint8_t n = Wire.requestFrom(TOPHAT_ADDR, (uint8_t)1);
  if (n > 0 && Wire.available()) {
    health = Wire.read();
  } else {
    Serial.println("tophat: no reply");     // keep last known health
  }
  return health;
}

uint8_t tophatHealth() {
  return health;
}
