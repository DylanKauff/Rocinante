// Arm test: move the arm servo from the serial monitor. Uses the real arm settings from srcS2/main.cpp.
//   pio run -e s2_arm_test -t upload -t monitor
// Type in the monitor, then Enter:
//   up       glide to the up angle
//   score    glide to the score angle
//   down     glide to the down angle
//   a 120    change the angle of the position the arm is in now (up, score or down) to 120 deg, and glide there.
//            Tuning: "down", then "a ..." until the claw sits right at the floor; same for "score" and "up".
//            Copy the printed numbers into Arm arm{...} in srcS2/main.cpp (this test doesn't save them).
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

// Pull in the real main.cpp (for the arm's pin + angles), with its setup()/loop() renamed.
#define setup robot_setup
#define loop robot_loop
#include "../../srcS2/main.cpp"
#undef setup
#undef loop

bool moving = false;   // print once when the arm arrives

void printAngles() {
  Serial.printf("  -> main.cpp: .upDeg = %d, .scoreDeg = %d, .downDeg = %d\n", arm.upDeg, arm.scoreDeg, arm.downDeg);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  armServo.begin();
  arm.begin();   // goes straight to upDeg
  Serial.printf("\nArm test (glide %.0f deg/s). Type: up, score, down, or a <deg>. Arm is UP.\n", arm.degPerS);
  printAngles();
}

void loop() {
  arm.update();   // glide one step

  if (moving && armServo.angle == arm.targetDeg()) {
    moving = false;
    Serial.printf("arrived: %s at %d deg\n", arm.name(), arm.targetDeg());
  }

  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd == "up") arm.moveTo(ARM_UP);
  else if (cmd == "score") arm.moveTo(ARM_SCORE);
  else if (cmd == "down") arm.moveTo(ARM_DOWN);
  else if (cmd.startsWith("a ")) {
    int deg = constrain(cmd.substring(2).toInt(), 0, armServo.rangeDeg);
    if (arm.position == ARM_UP) arm.upDeg = deg;             // retune the position it's in now
    else if (arm.position == ARM_SCORE) arm.scoreDeg = deg;
    else arm.downDeg = deg;
    printAngles();
  } else {
    Serial.println("? type: up, score, down, or a <deg>");
    return;
  }
  moving = true;
  Serial.printf("going %s to %d deg ...\n", arm.name(), arm.targetDeg());
}
