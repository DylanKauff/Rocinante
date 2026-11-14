// Shared I2C bus: one place that sets the pins and speed for every I2C device.

#include <Arduino.h>
#include <Wire.h>
#include "comms/i2c_bus.h"

/// I2C data pin.
static const int PIN_SDA = 21;
/// I2C clock pin.
static const int PIN_SCL = 22;
/// Bus speed in Hz (40 kHz, as the Top Hat used in recitation 11).
static const uint32_t I2C_FREQ = 40000;

/// true once the bus has been started.
static bool started = false;

void i2cSetup() {
  if (started) return;
  Wire.begin(PIN_SDA, PIN_SCL, I2C_FREQ);
  started = true;
}
