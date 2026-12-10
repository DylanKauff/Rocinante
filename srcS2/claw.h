// Claw: two servos that tilt in toward each other to clamp a cube. Web button: Close / Open.
// Each servo has its own open and closed angle, so a mirrored servo just gets its numbers flipped
// (e.g. left 90 -> 60, right 90 -> 120 = both tilt 30 deg inward).
#pragma once
#include "servo.h"

struct Claw {
  ServoMotor& left;    ///< Left claw servo.
  ServoMotor& right;   ///< Right claw servo.
  int leftOpenDeg;     ///< Left servo angle when open (deg).
  int leftClosedDeg;   ///< Left servo angle when clamped on a cube (deg). Tilts the wrong way? flip it around leftOpenDeg.
  int rightOpenDeg;    ///< Right servo angle when open (deg).
  int rightClosedDeg;  ///< Right servo angle when clamped on a cube (deg). Tilts the wrong way? flip it around rightOpenDeg.

  bool closed = false;   // web page button; starts open

  void begin();                  // once in setup(), after both servos' begin(): open
  void setClosed(bool close);    // true = clamp, false = open
  void openHalf();               // halfway between closed and open (low goal: a full open can catch on the goal)
};
