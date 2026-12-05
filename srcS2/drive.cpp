#include <Arduino.h>
#include "drive.h"

// ---------------- Motor ----------------

void Motor::begin() {
  ledcAttach(in1, pwmHz, 10);   // 10-bit PWM: duty 0..1023
  ledcAttach(in2, pwmHz, 10);
  ledcWrite(in1, 0);
  ledcWrite(in2, 0);
}

void Motor::set(float power) {
  power = constrain(power, -1, 1);
  int duty = fabs(power) * 1023;
  if (power > 0)      { ledcWrite(in1, duty); ledcWrite(in2, 0);    dir = 1;  }
  else if (power < 0) { ledcWrite(in1, 0);    ledcWrite(in2, duty); dir = -1; }
  else                { ledcWrite(in1, 0);    ledcWrite(in2, 0); }
}

// ---------------- Encoder ----------------

// Interrupt: runs on every rising edge of THIS encoder's pin. Kept tiny and in fast memory (IRAM)
// so it never holds up other interrupts (the Vive) for more than ~1 us.
void IRAM_ATTR Encoder::onEdge(void* self) {
  Encoder* e = (Encoder*)self;
  unsigned long now = micros();
  if (now - e->lastEdgeUs < e->minGapUs) return;   // too soon after the last edge: noise
  e->lastEdgeUs = now;
  e->ticks = e->ticks + 1;
}

void Encoder::begin() {
  pinMode(pin, INPUT);   // GPIO 34-39 have no internal pull-up: the sensor must drive the line
  attachInterruptArg(digitalPinToInterrupt(pin), onEdge, this, RISING);   // `this` = only this encoder
}

long Encoder::count() {
  uint32_t now = ticks;   // one 32-bit read is atomic: no need to pause interrupts
  total += (long)(now - lastTicks) * motor.dir;
  lastTicks = now;
  return total;
}

float Encoder::speed() {
  long nowCount = count();
  unsigned long nowTime = micros();
  long dCount = nowCount - lastCount;
  float dt = (nowTime - lastTime) / 1e6;
  lastCount = nowCount;
  lastTime = nowTime;
  return dt > 0 ? dCount / dt : 0;
}

// ---------------- Pid ----------------

float Pid::update(float target, float measured, float dt) {
  if (target == 0) { integral = 0; prevError = 0; return 0; }
  if (dt <= 0) return 0;
  float error = target - measured;
  float p = kp * error;                                     // P: error now
  integral = constrain(integral + ki * error * dt, -1, 1);  // I: built-up error, capped
  float d = kd * (error - prevError) / dt;                  // D: how fast the error changes
  prevError = error;
  return constrain(p + integral + d, -1, 1);
}

// ---------------- DiffDrive ----------------

void DiffDrive::begin() {
  leftMotor.begin();
  rightMotor.begin();
  leftEnc.begin();
  rightEnc.begin();
}

void DiffDrive::set(float speed, float turn) {
  leftTarget  = speed - turn;
  rightTarget = speed + turn;
}

void DiffDrive::update() {
  unsigned long now = millis();
  if (now - lastControl < controlMs) return;
  float dt = (now - lastControl) / 1e3;
  lastControl = now;
  leftMotor.set(leftPid.update(leftTarget, leftEnc.speed(), dt));
  rightMotor.set(rightPid.update(rightTarget, rightEnc.speed(), dt));
}

long DiffDrive::turnCounts() {
  return rightEnc.count() - leftEnc.count();
}
