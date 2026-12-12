// TEMPORARY claw test on the C3 board: the robot's real claw code (srcS2/actuators/servo + claw), driven from serial.
//   pio run -e c3_claw_test -t upload -t monitor
// The VIVES are wired to C3 GPIO 0 and 1 now: UNPLUG both before running this (it drives those pins).
// Wiring: left servo signal -> C3 GPIO 0, right -> C3 GPIO 1, servo + -> 5 V, servo - -> GND (shared with the C3).
// Type in the serial monitor, then Enter:
//   c        close (clamp)          o        open
//   l 45     left servo to 45 deg   r 200    right servo to 200 deg   (to find your open/closed numbers)
// When it grips well, copy the numbers into Claw claw{...} in srcS2/main.cpp.
#include <Arduino.h>
#include "actuators/servo.h"
#include "actuators/claw.h"

// Same settings as srcS2/main.cpp, except the pins (the C3's 16/17 belong to its flash chip).
ServoMotor clawLeftServo {.pin = 0, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
ServoMotor clawRightServo{.pin = 1, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
// Claw claw{.left = clawLeftServo, .right = clawRightServo,
//           .leftOpenDeg  = 1,   .leftClosedDeg  = 30,
//           .rightOpenDeg = 269, .rightClosedDeg = 239};

Claw claw{.left = clawLeftServo, .right = clawRightServo,
          .leftOpenDeg  = 267, .leftClosedDeg  = 219,    // tilts the wrong way? use 120
          .rightOpenDeg = 3, .rightClosedDeg = 43};  // tilts the wrong way? use 60

void setup() {
  Serial.begin(115200);
  delay(500);
  clawLeftServo.begin();
  clawRightServo.begin();
  claw.begin();   // open
  Serial.println("claw test: c = close, o = open, l <deg> / r <deg> = move one servo");
}

void loop() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line == "c") claw.setClosed(true);
  else if (line == "o") claw.setClosed(false);
  else if (line.startsWith("l ")) clawLeftServo.setAngle(line.substring(2).toInt());
  else if (line.startsWith("r ")) clawRightServo.setAngle(line.substring(2).toInt());
  else { Serial.println("? use c, o, l <deg>, r <deg>"); return; }
  Serial.printf("left %d deg   right %d deg   (%s)\n", clawLeftServo.angle, clawRightServo.angle,
                claw.closed ? "closed" : "open");
}
