// IR beacon frequency, read over I2C from the ItsyBitsy beacon node (25 / 662 / 0 Hz).
// The node does the measuring; this file just asks it every POLL_MS.
// Old ESP32-only version: git checkout beacon-onboard -- src/sensors/beacon.cpp

#include <Arduino.h>
#include <Wire.h>
#include "sensors/beacon.h"
#include "comms/i2c_bus.h"
#include "beacon_node/beacon_protocol.h"
#include "debug_log.h"

/// How often to ask the beacon node, in ms (keeps the shared I2C bus light).
static const unsigned long POLL_MS = 20;

/// millis() of the last time we asked.
static unsigned long lastPoll = 0;
/// Latest result: 25, 662, or 0.
static int freq = 0;

void beaconSetup() {
  i2cSetup();
}

void beaconUpdate() {
  if (millis() - lastPoll < POLL_MS) return;
  lastPoll = millis();

  // ask the node for its 2-byte answer
  uint8_t n = Wire.requestFrom(BEACON_NODE_ADDR, BEACON_REPLY_LEN);
  if (n == BEACON_REPLY_LEN) {
    int lo = Wire.read();
    int hi = Wire.read();
    freq = lo | (hi << 8);
  } else {
    freq = 0;   // node not answering = treat as "no beacon"
    LOG_EVERY(1000, "beacon node: no reply on I2C (check wiring/power)");
  }
}

int beaconFrequency() {
  return freq;
}
