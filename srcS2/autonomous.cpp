#include <Arduino.h>
#include "autonomous.h"

void Autonomous::start() {
  on = true;
}

void Autonomous::stop() {
  on = false;
  drive.stop();
}

void Autonomous::update() {
  if (!on) return;

  const char* doing;   // what it decided, for the serial print
  if (!tof.fresh()) {
    drive.stop();
    doing = "no ToF data: stopped";
  } else if (tof.front != 0 && tof.front < cornerMm) {
    drive.set(0, spinTurn);   // + turn = left
    doing = "corner: spin left";
  } else if (tof.right == 0) {
    drive.set(speed, -maxTurn);   // - turn = right
    doing = "no wall: curve right";
  } else {
    float error = tof.right - wallMm;                          // + = too far from the wall
    float turn = constrain(-kp * error, -maxTurn, maxTurn);   // too far -> turn right (-)
    drive.set(speed, turn);
    doing = "following";
  }

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("auto  L %4u  F %4u  R %4u  -> %s\n", tof.left, tof.front, tof.right, doing);
  }
}
