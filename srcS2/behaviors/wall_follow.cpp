#include <Arduino.h>
#include "wall_follow.h"

void Autonomous::start() {
  on = true;
}

void Autonomous::stop() {
  on = false;
  drive.stop();
}

void Autonomous::update() {
  if (!on) return;
  step();
}

void Autonomous::step(bool leftWall, bool useFront) {
  if (!tof.fresh()) {
    drive.stop();
    if (millis() - lastPrint >= 200) {
      lastPrint = millis();
      Serial.println("auto  no ToF data: stopped");
    }
    return;
  }

  // ToF reads 0 = nothing in range
  uint16_t side = leftWall ? tof.left : tof.right;
  float wall  = side != 0 ? side : noWallMm;
  float front = tof.front != 0 && useFront ? tof.front : frontStartMm;   // nothing ahead (or ignored) = not close

  // mirror: +1 = right wall (turn right toward it, corners left), -1 = left wall (turn left toward it, corners right)
  float mirror = leftWall ? -1 : 1;

  // wall term: + error = too far from the wall -> turn toward it
  float wallTurn = mirror * constrain(-kp * (wall - wallMm), -maxTurn, maxTurn);

  // closeness: 0 = front wall far (frontStartMm+), 1 = front wall at frontStopMm or closer
  float closeness = constrain((frontStartMm - front) / float(frontStartMm - frontStopMm), 0, 1);

  float v    = speed * (1 - closeness);                              // slow down as the front wall nears
  float turn = wallTurn * (1 - closeness) + mirror * cornerTurn * closeness;  // wall steering fades out, corner turn fades in
  drive.set(v, turn);

  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("auto  L %4u  F %4u  R %4u  | %s wall%s  close %.2f  speed %4.0f  turn %+4.0f\n",
                  tof.left, tof.front, tof.right, leftWall ? "LEFT" : "right", useFront ? "" : ", front off",
                  closeness, v, turn);
  }
}
