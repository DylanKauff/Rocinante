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

void Motor::brake() {
  ledcWrite(in1, 1023);   // both sides high: the motor's own generated current brakes it
  ledcWrite(in2, 1023);   // (dir stays: the wheel is still rolling that way while it stops)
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
  // Never push against the target's direction: a reverse kick flips motor.dir while the wheel still rolls
  // forward, the encoder then counts backwards, and the controller slams full power -> jerky.
  if (target > 0) return constrain(p + integral + d, 0, 1);
  return constrain(p + integral + d, -1, 0);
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

void DiffDrive::stop() {
  set(0, 0);
}

void DiffDrive::update() {
  unsigned long now = millis();
  if (now - lastControl < controlMs) return;
  float dt = (now - lastControl) / 1e3;
  lastControl = now;
  float leftSpeed = leftEnc.speed(), rightSpeed = rightEnc.speed();   // real speed (counts/s)
  float leftPower = leftPid.update(leftTarget, leftSpeed, dt);         // -1..1
  float rightPower = rightPid.update(rightTarget, rightSpeed, dt);
  // target 0 (key released, STOP, stop()) = brake, so the robot stops instead of coasting
  if (leftTarget == 0) leftMotor.brake(); else leftMotor.set(leftPower);
  if (rightTarget == 0) rightMotor.brake(); else rightMotor.set(rightPower);

  // target vs real: real stays below target = P too low; real swings up and down = P too high
  if (printMs && now - lastPrint >= printMs) {
    lastPrint = now;
    Serial.printf("drive  L target %5.0f real %5.0f power %4.2f  |  R target %5.0f real %5.0f power %4.2f\n",
                  leftTarget, leftSpeed, leftPower, rightTarget, rightSpeed, rightPower);
  }
}

long DiffDrive::turnCounts() {
  return rightEnc.count() - leftEnc.count();
}
