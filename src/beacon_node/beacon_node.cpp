// ItsyBitsy 32u4 beacon node: measures the IR beacon frequency and drives the pan servo.
// I2C slave to the ESP32 (address in beacon_protocol.h). Built by the "beacon_node" env.

#include <Arduino.h>
#include <Wire.h>
#include <Servo.h>
#include "beacon_node/beacon_protocol.h"

/// IR circuit output. Pin 7 = INT6, one of the 32u4's hardware interrupt pins.
static const int PIN_IR = 7;
/// Servo signal pin.
static const int PIN_SERVO = 9;
/// No pulse for this long (us) = beacon not visible.
static const unsigned long TIMEOUT_US = 100000;

/// Time between the last two rising edges (us). Written by the IR interrupt.
static volatile unsigned long period = 0;
/// micros() of the most recent rising edge. Written by the IR interrupt.
static volatile unsigned long lastEdge = 0;
/// Latest result 0 / 25 / 662. Read by the I2C interrupt.
static volatile uint16_t freq = 0;
/// Servo pulse (us) the ESP32 asked for; -1 = nothing new.
static volatile int newPulseUs = -1;

/// The pan servo.
static Servo servo;

/// Interrupt: every rising edge of the IR signal -> record the period.
static void irISR() {
  unsigned long now = micros();
  period = now - lastEdge;
  lastEdge = now;
}

/// I2C interrupt: the ESP32 sent us bytes (a command).
static void onReceive(int n) {
  if (n >= 3 && Wire.read() == CMD_SERVO_US) {
    int lo = Wire.read();
    int hi = Wire.read();
    newPulseUs = lo | (hi << 8);
  }
  while (Wire.available()) Wire.read();   // throw away anything unexpected
}

/// I2C interrupt: the ESP32 asked for data -> send the beacon frequency.
static void onRequest() {
  uint16_t f = freq;
  uint8_t reply[BEACON_REPLY_LEN] = {(uint8_t)(f & 0xFF), (uint8_t)(f >> 8)};
  Wire.write(reply, BEACON_REPLY_LEN);
}

void setup() {
  pinMode(PIN_IR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_IR), irISR, RISING);

  servo.attach(PIN_SERVO, 400, 2600);   // allow the full pulse range a 270° servo needs

  Wire.begin(BEACON_NODE_ADDR);
  // Wire turns on the 32u4's internal pull-ups, which pull SDA/SCL up to the 32u4's
  // supply voltage. Turn them off: the bus must only be pulled up to 3.3 V (ESP32 safe).
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
}

void loop() {
  // move the servo here, not inside the I2C interrupt (servo code is too slow for an interrupt)
  noInterrupts();
  int pulse = newPulseUs;
  newPulseUs = -1;
  interrupts();
  if (pulse >= 0) servo.writeMicroseconds(pulse);

  // copy the IR interrupt's values with interrupts paused: the 32u4 is 8-bit, so reading a
  // 32-bit number takes several steps and an interrupt could change it halfway
  noInterrupts();
  unsigned long last = lastEdge;
  unsigned long p = period;
  interrupts();

  // classify (same ranges as before)
  uint16_t f = 0;
  if (micros() - last <= TIMEOUT_US && p > 0) {
    float hz = 1e6 / p;
    if (hz > 15 && hz < 40) f = 25;
    else if (hz > 500 && hz < 850) f = 662;
  }
  freq = f;
}
