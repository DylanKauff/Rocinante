// TEMPORARY motor test: each wheel forward then reverse at 40%, then stop forever.
// Prints encoder counts after each step. Delete this file + its env when done.

#include <Arduino.h>
#include "drivetrain/hbridge.h"
#include "drivetrain/encoder.h"

/// Test power (0..1). Kept low on purpose.
static const float POWER = 1;
/// How long each step runs (ms).
static const unsigned long STEP_MS = 1500;

/// Run one wheel at a power for STEP_MS, then stop and print the encoder count.
static void step(Wheel w, float power, const char* name) {
  Serial.printf("%s ... ", name);
  hbridgeSet(w, power);
  delay(STEP_MS);
  hbridgeSet(w, 0);
  Serial.printf("done | encoder L %ld  R %ld\n", encoderCount(LEFT), encoderCount(RIGHT));
  delay(700);
}

void setup() {
  Serial.begin(115200);
  hbridgeSetup();
  encoderSetup();
  Serial.println("\nMotor test starts in 3 s (wheels off the ground!)");
  delay(3000);

  step(LEFT,   POWER, "LEFT  forward");
  step(LEFT,  -POWER, "LEFT  reverse");
  step(RIGHT,  POWER, "RIGHT forward");
  step(RIGHT, -POWER, "RIGHT reverse");

  Serial.println("Test done. Motors stopped. Press RESET to run again.");
}

void loop() {}
