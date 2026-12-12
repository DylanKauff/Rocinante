// Servo test: all 3 servos (claw left + right, arm) from the serial monitor.
//   pio run -e s2_servo_test -t upload -t monitor
// Standalone, like main.cpp: every servo and its numbers are declared in the block below. Change them here.
// When they look right, copy them into the same objects in srcS2/main.cpp.
// Type in the monitor, then Enter:
//   c        close the claw            o        open the claw
//   up       arm to upDeg     score    arm to scoreDeg     down     arm to downDeg
//   a 120    arm to 120 deg (glides), to find the right numbers
#include <Arduino.h>
#include "actuators/servo.h"
#include "actuators/claw.h"
#include "actuators/arm.h"

// ============================== servo setup ==============================

// Claw: 2 servos (270 deg) tilt inward to clamp a cube. Tested numbers.
ServoMotor clawLeftServo {.pin = 21, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
ServoMotor clawRightServo{.pin = 16, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
Claw claw{.left = clawLeftServo, .right = clawRightServo,
          .leftOpenDeg  = 267, .leftClosedDeg  = 222,
          .rightOpenDeg = 3,   .rightClosedDeg = 40};

// Arm: 1 servo swings the claw (up / score / down), gliding at degPerS. Starts at upDeg (stowed).
ServoMotor armServo{.pin = 17, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
Arm arm{.servo    = armServo,
        .upDeg    = 0,      // where the arm starts, and where "up" sends it
        .scoreDeg = 65,     // where "score" sends it
        .downDeg  = 125,    // where "down" sends it
        .degPerS  = 90};    // glide speed (deg/s)

// =========================================================================

bool moving = false;   // print once when the arm arrives

void setup() {
  Serial.begin(115200);
  delay(500);
  clawLeftServo.begin();
  clawRightServo.begin();
  claw.begin();      // open
  armServo.begin();
  arm.begin();       // straight to upDeg
  Serial.printf("\nServo test. Claw OPEN (left %d, right %d). Arm at %d deg.\n", clawLeftServo.angle,
                clawRightServo.angle, armServo.angle);
  Serial.println("Type: c = close claw, o = open claw, up / score / down = arm, a <deg> = arm to an angle");
}

void loop() {
  arm.update();   // arm glides one step

  if (moving && armServo.angle == arm.targetDeg()) {
    moving = false;
    Serial.printf("arm arrived at %d deg\n", arm.targetDeg());
  }

  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd == "c" || cmd == "o") {
    claw.setClosed(cmd == "c");
    Serial.printf("claw %s: left %d deg, right %d deg\n", claw.closed ? "CLOSED" : "OPEN", clawLeftServo.angle,
                  clawRightServo.angle);
    return;
  }
  if (cmd == "up") arm.moveTo(ARM_UP);
  else if (cmd == "score") arm.moveTo(ARM_SCORE);
  else if (cmd == "down") arm.moveTo(ARM_DOWN);
  else if (cmd.startsWith("a ")) {
    arm.upDeg = constrain(cmd.substring(2).toInt(), 0, armServo.rangeDeg);   // reuse "up" as "go to this angle"
    arm.moveTo(ARM_UP);
  } else {
    Serial.println("? type: c, o, up, score, down, or a <deg>");
    return;
  }
  moving = true;
  Serial.printf("arm going to %d deg ...\n", arm.targetDeg());
}
