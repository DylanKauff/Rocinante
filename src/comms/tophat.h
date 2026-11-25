// Top Hat (I2C, address 0x28): every 500 ms, report how many WiFi packets we used and read back our health.
#pragma once
#include <Arduino.h>

/// Start I2C on the Top Hat pins (SDA = GPIO 27, SCL = GPIO 14). Call once in setup().
void tophatSetup();

/// Count one WiFi packet. Call from every web request handler.
void tophatCountPacket();

/// Every 500 ms: send the packet count, then read health. Call every loop().
void tophatUpdate();

/// Last health the Top Hat reported (starts at 100 until the first reply).
uint8_t tophatHealth();

/// true while health > 0. When false the robot must not move.
bool tophatAlive();
