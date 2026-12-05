#include <Wire.h>
#include "tophat.h"

void TopHat::begin() {
  Wire.begin(sda, scl, i2cHz);
}

void TopHat::update() {
  if (millis() - lastSend < periodMs) return;
  lastSend = millis();

  // send packets since last time
  Wire.beginTransmission(address);
  Wire.write(packets);
  Wire.endTransmission();
  packets = 0;

  // read 1 byte of health (keep the old value if no reply)
  if (Wire.requestFrom(address, (uint8_t)1) > 0 && Wire.available()) health = Wire.read();
}
