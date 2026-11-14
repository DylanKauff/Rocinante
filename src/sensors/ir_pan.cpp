// IR pan servo: angle -> pulse width (us), sent over I2C to the ItsyBitsy beacon node,
// which drives the servo. Servo settings live HERE so there's one place to tune them.
// Old ESP32-only version: git checkout beacon-onboard -- src/sensors/ir_pan.cpp

#include <Arduino.h>
#include <Wire.h>
#include "sensors/ir_pan.h"
#include "comms/i2c_bus.h"
#include "beacon_node/beacon_protocol.h"

// ---- servo settings (change these for a different servo) ----

/// Full travel of the servo in degrees.
static const int SERVO_RANGE_DEG = 270;
/// Pulse width (us) that means 0 degrees. Tune at lab.
static const int PULSE_MIN_US    = 500;
/// Pulse width (us) that means SERVO_RANGE_DEG. Tune at lab.
static const int PULSE_MAX_US    = 2500;

/// Last angle commanded (degrees).
static int currentAngle = SERVO_RANGE_DEG / 2;
/// Last pulse sent to the node (us); -1 = nothing sent yet.
static int lastSentUs = -1;

void irPanSetup() {
  i2cSetup();
  irPanSetAngle(irPanCenter());   // start pointing straight ahead
}

void irPanSetAngle(int deg) {
  deg = constrain(deg, 0, SERVO_RANGE_DEG);
  currentAngle = deg;

  // angle -> pulse width
  int pulseUs = PULSE_MIN_US + (PULSE_MAX_US - PULSE_MIN_US) * deg / SERVO_RANGE_DEG;

  // only talk on the bus when the pulse actually changes
  if (pulseUs == lastSentUs) return;
  lastSentUs = pulseUs;

  Wire.beginTransmission(BEACON_NODE_ADDR);
  Wire.write(CMD_SERVO_US);
  Wire.write(pulseUs & 0xFF);   // low byte
  Wire.write(pulseUs >> 8);     // high byte
  Wire.endTransmission();
}

int irPanAngle()  { return currentAngle; }
int irPanRange()  { return SERVO_RANGE_DEG; }
int irPanCenter() { return SERVO_RANGE_DEG / 2; }
