// Arm: one servo on the chassis that swings the claw. 3 positions, one web button each: Up / Score / Down.
// It glides to the new angle at degPerS instead of snapping, so it doesn't fling the cube or jolt the robot.
#pragma once
#include "servo.h"

// The 3 places the arm can go.
enum ArmPosition { ARM_UP, ARM_SCORE, ARM_DOWN };

struct Arm {
  ServoMotor& servo;   ///< Arm servo.
  int upDeg;           ///< Servo angle with the claw lifted / stowed (deg). The arm starts here.
  int scoreDeg;        ///< Servo angle for dropping the cube into a goal (deg).
  int downDeg;         ///< Servo angle with the claw down at the floor (deg).
  float degPerS;       ///< Glide speed (deg/s). Lower = gentler.

  ArmPosition position = ARM_UP;   // where it's going (web page buttons); starts up
  float pos = upDeg;               // angle right now while gliding (deg)
  unsigned long lastUpdate = 0;

  void begin();                     // once in setup(), after servo.begin(): go straight to upDeg
  void moveTo(ArmPosition where);   // ARM_UP / ARM_SCORE / ARM_DOWN (glides there in update())
  int targetDeg();                  // angle of the position it's going to (deg)
  const char* name();               // "up" / "score" / "down"
  void update();                    // every loop(): one glide step every 20 ms
};
