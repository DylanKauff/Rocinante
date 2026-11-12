// Hobby servo driven with LEDC PWM (same hardware as the motors, different settings).
// A servo reads the WIDTH of a pulse that repeats every 20 ms (50 Hz):
//   ~500 us wide -> 0 deg,  ~1500 us -> 90 deg,  ~2500 us -> 180 deg

#include <Arduino.h>
#include "turret.h"

static const int PIN_SERVO    = -1;
static const int SERVO_FREQ   = 50;      // Hz -> one pulse every 20,000 us
static const int SERVO_BITS   = 14;      // duty range 0..16383
static const int PERIOD_US    = 20000;   // 1,000,000 / SERVO_FREQ
static const int MAX_DUTY     = 16383;   // 2^14 - 1
static const int PULSE_MIN_US = 500;     // pulse width at 0 deg   (tune at lab)
static const int PULSE_MAX_US = 2500;    // pulse width at 180 deg (tune at lab)

static int currentAngle = 90;

void turretSetup() {
  ledcAttach(___, ___, ___);             // STEP 1
  turretSetAngle(90);                    // start pointing straight ahead
}

void turretSetAngle(int deg) {
  deg = constrain(deg, 0, 180);
  currentAngle = deg;

  // STEP 2: angle (0..180) -> pulse width (PULSE_MIN_US..PULSE_MAX_US)
  int pulseUs = ___;

  // STEP 3: pulse width -> duty (what fraction of the 20,000 us period is ON)
  int duty = ___;

  ledcWrite(PIN_SERVO, duty);
}

int turretAngle() {
  return currentAngle;
}
