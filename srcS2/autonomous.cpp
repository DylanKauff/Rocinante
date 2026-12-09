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

  if (!tof.fresh()) {
    drive.stop();
    if (millis() - lastPrint >= 200) {
      lastPrint = millis();
      Serial.println("auto  no ToF data: stopped");
    }
    return;
  }

  // ToF reads 0 = nothing in range
  float right = tof.right != 0 ? tof.right : noWallMm;
  float front = tof.front != 0 ? tof.front : frontStartMm;   // nothing ahead = not close at all

  // wall term: + error = too far from the wall -> turn right (-)
  float wallTurn = constrain(-kp * (right - wallMm), -maxTurn, maxTurn);

  // closeness: 0 = front wall far (frontStartMm+), 1 = front wall at frontStopMm or closer
  float closeness = constrain((frontStartMm - front) / float(frontStartMm - frontStopMm), 0, 1);

  float v    = speed * (1 - closeness);                              // slow down as the front wall nears
  float turn = wallTurn * (1 - closeness) + cornerTurn * closeness;  // wall steering fades out, left turn fades in
  drive.set(v, turn);

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("auto  L %4u  F %4u  R %4u  | close %.2f  speed %4.0f  turn %+4.0f\n",
                  tof.left, tof.front, tof.right, closeness, v, turn);
  }
}
