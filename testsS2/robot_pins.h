// checkRobotPins(): checks every pin srcS2/main.cpp uses exists on this chip.
// Include AFTER srcS2/main.cpp: it reads the pins straight from main's objects, so it never goes stale.
#pragma once
#include "check.h"

inline bool checkRobotPins() {
  Serial.println("\n-- pins (from srcS2/main.cpp) --");
  bool ok = true;
  ok = checkPin("left motor in1", leftMotor.in1, true) && ok;
  ok = checkPin("left motor in2", leftMotor.in2, true) && ok;
  ok = checkPin("right motor in1", rightMotor.in1, true) && ok;
  ok = checkPin("right motor in2", rightMotor.in2, true) && ok;
  ok = checkPin("left encoder", leftEnc.pin, false) && ok;
  ok = checkPin("right encoder", rightEnc.pin, false) && ok;
  ok = checkPin("IR servo", irServo.pin, true) && ok;
  ok = checkPin("claw left servo", clawLeftServo.pin, true) && ok;
  ok = checkPin("claw right servo", clawRightServo.pin, true) && ok;
  ok = checkPin("arm servo", armServo.pin, true) && ok;
  ok = checkPin("beacon", beacon.pin, false) && ok;
  ok = checkPin("vive left", viveLeft.pin, false) && ok;
  ok = checkPin("vive right", viveRight.pin, false) && ok;
  ok = checkPin("top hat SDA", tophat.sda, true) && ok;
  ok = checkPin("top hat SCL", tophat.scl, true) && ok;
  if (!ok) Serial.println("Fix the FAIL pins in srcS2/main.cpp, then run this test again.");
  return ok;
}
