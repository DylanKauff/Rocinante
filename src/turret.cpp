// Hobby servo driven with LEDC PWM (same hardware as the motors, different settings).
// A servo reads the WIDTH of a pulse that repeats every 20 ms (50 Hz):
//   PULSE_MIN_US -> 0 deg,  halfway -> center,  PULSE_MAX_US -> SERVO_RANGE_DEG

#include <Arduino.h>
#include "turret.h"

// ---- servo settings (change these for a different servo) ----
static const int SERVO_RANGE_DEG = 270;     // full travel of the servo, in degrees
static const int PULSE_MIN_US    = 500;     // pulse width at 0 deg               (tune at lab)
static const int PULSE_MAX_US    = 2500;    // pulse width at SERVO_RANGE_DEG     (tune at lab)
static const int PIN_SERVO       = -1;

// ---- PWM settings ----
static const int SERVO_FREQ = 50;      // Hz -> one pulse every 20,000 us
static const int SERVO_BITS = 14;      // duty range 0..16383
static const int PERIOD_US  = 20000;   // 1,000,000 / SERVO_FREQ
static const int MAX_DUTY   = 16383;   // 2^14 - 1

static int currentAngle = SERVO_RANGE_DEG / 2;

void turretSetup() {
  ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_BITS);
  turretSetAngle(turretCenter());          // start pointing straight ahead
}

void turretSetAngle(int deg) {
  deg = constrain(deg, 0, SERVO_RANGE_DEG);
  currentAngle = deg;

  // angle (0..SERVO_RANGE_DEG) -> pulse width (PULSE_MIN_US..PULSE_MAX_US)
  int pulseUs = PULSE_MIN_US + (PULSE_MAX_US - PULSE_MIN_US) * deg / SERVO_RANGE_DEG;

  // pulse width -> duty (what fraction of the 20,000 us period is ON)
  int duty = pulseUs * MAX_DUTY / PERIOD_US;

  ledcWrite(PIN_SERVO, duty);
}

int turretAngle()  { return currentAngle; }
int turretRange()  { return SERVO_RANGE_DEG; }
int turretCenter() { return SERVO_RANGE_DEG / 2; }
