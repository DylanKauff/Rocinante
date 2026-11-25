// IR sweep: like face_beacon's SCAN step, but it never stops: 0 -> full range -> 0 -> ...

#include <Arduino.h>
#include "behaviors/ir_sweep.h"
#include "sensors/ir_pan.h"

/// Sweep speed in degrees/s (slower = beacon readings line up better with the angle).
static const float SWEEP_DEG_PER_S = 60;

/// true = sweeping (default on).
static bool enabled = true;
/// Where the servo points right now (degrees, decimal for smooth motion).
static float sweepPos = -1;   // -1 = not started yet
/// Sweep direction: +1 toward higher angles, -1 toward lower.
static int sweepDir = 1;
/// millis() of the last step.
static unsigned long lastUpdate = 0;

void irSweepSetEnabled(bool on) {
  if (on && !enabled) {
    sweepPos = irPanAngle();   // continue from where the servo is (no sudden jump)
    lastUpdate = millis();
  }
  if (!on) irPanSetAngle(irPanCenter());   // off -> look straight ahead
  enabled = on;
}

bool irSweepEnabled() {
  return enabled;
}

void irSweepUpdate() {
  if (!enabled) return;

  unsigned long now = millis();
  if (sweepPos < 0) {          // first call: start from the servo's current angle
    sweepPos = irPanAngle();
    lastUpdate = now;
    return;
  }
  // servos only take a new position every 20 ms (50 Hz), so don't rewrite the PWM faster than that.
  // (Writing it every loop also delays other interrupts and breaks the Vive's timing.)
  if (now - lastUpdate < 20) return;
  float dt = (now - lastUpdate) / 1000.0;   // seconds since last step
  lastUpdate = now;

  sweepPos += SWEEP_DEG_PER_S * sweepDir * dt;

  // hit an end -> turn around
  if (sweepPos >= irPanRange()) {
    sweepPos = irPanRange();
    sweepDir = -1;
  } else if (sweepPos <= 0) {
    sweepPos = 0;
    sweepDir = 1;
  }

  irPanSetAngle((int)sweepPos);
}
