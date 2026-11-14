// Shared I2C bus (GPIO 21 SDA / 22 SCL): beacon node, Top Hat, ToF multiplexer all use it.
#pragma once

/// Start the I2C bus. Safe to call from every module's setup; it only starts once.
void i2cSetup();
