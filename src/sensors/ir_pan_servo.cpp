// IR pan servo: angle -> pulse width (us) -> PWM duty at 50 Hz.

#include <Arduino.h>
#include "sensors/ir_pan_servo.h"

// ---- servo settings (change these for a different servo) ----

/// Full travel of the servo in degrees.
static const int SERVO_RANGE_DEG = 270;
/// Pulse width (us) that means 0 degrees. Tune at lab.
static const int PULSE_MIN_US    = 500;
/// Pulse width (us) that means SERVO_RANGE_DEG. Tune at lab.
static const int PULSE_MAX_US    = 2500;
/// Servo signal pin.
static const int PIN_SERVO       = 8;

// ---- PWM settings ----

/// Servos expect one pulse every 20 ms = 50 Hz.
static const int SERVO_FREQ = 50;
/// PWM resolution in bits (14 bits -> duty 0..16383).
static const int SERVO_BITS = 14;
/// Length of one PWM period in us (1,000,000 / SERVO_FREQ).
static const int PERIOD_US  = 20000;
/// Largest duty value (100% on) for SERVO_BITS.
static const int MAX_DUTY   = 16383;

/// Last angle commanded (degrees).
static int currentAngle = SERVO_RANGE_DEG / 2;

void irPanSetup() {
  ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_BITS);
  irPanSetAngle(irPanCenter());   // start pointing straight ahead
}

void irPanSetAngle(int deg) {
  deg = constrain(deg, 0, SERVO_RANGE_DEG);
  currentAngle = deg;

  // angle -> pulse width
  int pulseUs = PULSE_MIN_US + (PULSE_MAX_US - PULSE_MIN_US) * deg / SERVO_RANGE_DEG;

  // pulse width -> duty (fraction of the 20 ms period that's ON)
  int duty = pulseUs * MAX_DUTY / PERIOD_US;

  ledcWrite(PIN_SERVO, duty);
}

int irPanAngle()  { return currentAngle; }
int irPanRange()  { return SERVO_RANGE_DEG; }
int irPanCenter() { return SERVO_RANGE_DEG / 2; }
