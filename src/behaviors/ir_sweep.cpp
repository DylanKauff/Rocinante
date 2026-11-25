// IR sweep: the pan servo starts all the way left, swings right to RIGHT_DEG, then back, over and over.
// On/off from the web page button; starts OFF (parked at the left end).

#include <Arduino.h>
#include "behaviors/ir_sweep.h"
#include "sensors/ir_pan.h"

// ---- trim these (servo degrees, 0..270) ----
/// Left end of the sweep: where the servo starts. 270 = all the way left.
static const int LEFT_DEG = 270;
/// Right end of the sweep. Raise it to sweep less. (0 slipped the gears: something stops it there.)
static const int RIGHT_DEG = 50;
/// Sweep speed in degrees/s (slower = beacon readings line up better with the angle).
static const float SWEEP_DEG_PER_S = 240;

/// true = sweeping. Starts off; the web page button turns it on and it stays on until pressed again.
static bool enabled = false;
/// Where the servo points right now (degrees, decimal for smooth motion).
static float sweepPos = LEFT_DEG;
/// true = moving from LEFT_DEG toward RIGHT_DEG.
static bool goingRight = true;
/// millis() of the last step.
static unsigned long lastUpdate = 0;

void irSweepSetup() {
  sweepPos   = LEFT_DEG;
  goingRight = true;
  irPanSetAngle(LEFT_DEG);  // start all the way left
}

void irSweepSetEnabled(bool on) {
  if (on && !enabled) lastUpdate = millis();  // continue from where it is (no jump)
  if (!on) irSweepSetup();                    // off -> park at the left end again
  enabled = on;
}

bool irSweepEnabled() {
  return enabled;
}

void irSweepUpdate() {
  if (!enabled) return;

  // servos only take a new position every 20 ms (50 Hz), so don't rewrite the PWM faster than that
  unsigned long now = millis();
  if (now - lastUpdate < 20) return;
  float step = SWEEP_DEG_PER_S * (now - lastUpdate) / 1000.0;  // degrees to move this time
  lastUpdate = now;

  // move toward the current target end; turn around when we reach it
  float target = goingRight ? RIGHT_DEG : LEFT_DEG;
  if (fabs(target - sweepPos) <= step) {
    sweepPos   = target;
    goingRight = !goingRight;
  } else {
    sweepPos += (target > sweepPos) ? step : -step;
  }

  irPanSetAngle((int)sweepPos);
}
