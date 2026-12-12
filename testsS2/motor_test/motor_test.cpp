// Motor + encoder test. Robot UP ON A STAND (wheels off the ground), motor battery on.
//   pio run -e s2_motor_test -t upload -t monitor
// Uses the real pins and encoder numbers from srcS2/main.cpp, so whatever you fix there is what gets tested.
// Type in the monitor, then Enter:
//   d   direction test: each wheel forward 2 s, then backward 2 s, prints encoder edges seen
//   r   one-rotation test: each wheel turns until it has counted ONE wheel turn's worth of edges
//       (EDGES_PER_TURN = 700, measured), then stops
//
// Direction test:
//   "FORWARD" but the wheel spins backward?  swap in1/in2 of that Motor in srcS2/main.cpp.
//   edges 0 while the wheel spins?            that wheel's encoder isn't wired / powered right.
// One-rotation test: put a tape mark on the wheel, line it up with a mark on the chassis, run "r", watch:
//   wheel stops after exactly 1 turn   -> countsDivider = 4 is right
//   only 1/4 turn                      -> countsDivider = 1
//   only 1/2 turn                      -> countsDivider = 2
//   (a few degrees past is fine: the wheel coasts a little after power cuts; "coasted" shows how much)
#include <Arduino.h>
#include "actuators/drive.h"
#include "actuators/servo.h"
#include "actuators/claw.h"
#include "actuators/arm.h"
#include "sensors/beacon.h"
#include "sensors/vive.h"
#include "location/pose.h"
#include "location/field_map.h"
#include "comms/tophat.h"
#include "comms/web.h"

// Pull in the real main.cpp (for its pins + encoder numbers), with its setup()/loop() renamed.
#define setup robot_setup
#define loop robot_loop
#include "../../srcS2/main.cpp"
#undef setup
#undef loop

const float POWER = 0.4;             // direction test motor power (0..1)
const float SLOW_POWER = 0.3;        // one-rotation test power: slow, so it doesn't coast far. Doesn't move? raise
const unsigned long RUN_MS = 2000;   // direction test: how long each step runs
const unsigned long REST_MS = 1000;  // pause between steps
const unsigned long STALL_MS = 5000; // one-rotation test: give up if it takes longer than this

// Direction test step: run one motor at `power` for RUN_MS, then stop and print the encoder edges it saw.
void runStep(const char* name, Motor& motor, Encoder& enc, float power) {
  Serial.printf("%-6s wheel %-8s ... ", name, power > 0 ? "FORWARD" : "BACKWARD");
  uint32_t start = enc.ticks;
  motor.set(power);
  delay(RUN_MS);
  motor.set(0);
  delay(300);   // let it coast to a stop so every edge is counted
  Serial.printf("encoder edges %lu\n", (unsigned long)(enc.ticks - start));
  delay(REST_MS);
}

// One-rotation step: run forward until `edges` encoder edges, stop, report.
void oneTurn(const char* name, Motor& motor, Encoder& enc, uint32_t edges) {
  Serial.printf("%-6s wheel: turning until %lu edges ... ", name, (unsigned long)edges);
  uint32_t start = enc.ticks;
  unsigned long t0 = millis();
  motor.set(SLOW_POWER);
  while (enc.ticks - start < edges && millis() - t0 < STALL_MS) delay(1);
  motor.set(0);
  uint32_t atStop = enc.ticks - start;
  delay(500);   // coast to a stop
  uint32_t total = enc.ticks - start;
  if (atStop < edges) Serial.printf("STALLED at %lu edges (raise SLOW_POWER or check the encoder)\n", (unsigned long)atStop);
  else Serial.printf("stopped at %lu, coasted to %lu  -> did the wheel turn exactly once?\n",
                     (unsigned long)atStop, (unsigned long)total);
  delay(REST_MS);
}

const uint32_t EDGES_PER_TURN = 700;   // measured: 700 encoder edges = 1 wheel turn

void setup() {
  Serial.begin(115200);
  delay(500);
  drive.begin();   // motors + encoders only: no WiFi, no other robot parts
  Serial.printf("\nMotor test. Robot on a stand! d = direction test, r = one-rotation test (%lu edges per turn)\n",
                (unsigned long)EDGES_PER_TURN);
}

void loop() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd == "d") {
    runStep("LEFT", leftMotor, leftEnc, POWER);
    runStep("LEFT", leftMotor, leftEnc, -POWER);
    runStep("RIGHT", rightMotor, rightEnc, POWER);
    runStep("RIGHT", rightMotor, rightEnc, -POWER);
  } else if (cmd == "r") {
    uint32_t edges = EDGES_PER_TURN;
    oneTurn("LEFT", leftMotor, leftEnc, edges);
    oneTurn("RIGHT", rightMotor, rightEnc, edges);
  } else {
    Serial.println("? type d or r, then Enter");
    return;
  }
  Serial.println("Done. d = direction test, r = one-rotation test.");
}
