#include <Arduino.h>
#include "servo.h"

// ---------------- ServoMotor ----------------

void ServoMotor::begin() {
  ledcAttach(pin, freqHz, 14);   // 14-bit PWM: duty 0..16383
  setAngle(center());
}

void ServoMotor::setAngle(int deg) {
  deg = constrain(deg, 0, rangeDeg);
  angle = deg;
  long pulseUs  = minUs + (long)(maxUs - minUs) * deg / rangeDeg;   // angle -> pulse width
  long periodUs = 1000000L / freqHz;                                // one PWM period
  ledcWrite(pin, pulseUs * 16383 / periodUs);                       // pulse width -> duty
}

// ---------------- ServoSweep ----------------

void ServoSweep::begin() {
  pos = startDeg;
  toEnd = true;
  servo.setAngle(startDeg);
}

void ServoSweep::setEnabled(bool enable) {
  if (enable && !on) lastUpdate = millis();   // start moving from where it is
  if (!enable) begin();                       // off -> back to start
  on = enable;
}

void ServoSweep::update() {
  if (!on) return;
  unsigned long now = millis();
  if (now - lastUpdate < 20) return;
  float step = degPerS * (now - lastUpdate) / 1000.0;
  lastUpdate = now;

  float target = toEnd ? endDeg : startDeg;
  if (fabs(target - pos) <= step) {   // reached the end: turn around
    pos = target;
    toEnd = !toEnd;
  } else {
    pos += (target > pos) ? step : -step;
  }
  servo.setAngle((int)pos);
}
