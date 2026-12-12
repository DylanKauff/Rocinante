// Field map in Vive units, built from 4 Marks + the field's dimensions (mm, from the rules + measured).
// Lighthouse moved? Re-Mark the 4 corners; everything else follows.
//
// Field frame (top view): u = mm along the field from the RED end wall, v = mm across from the BOTTOM wall
// (the long wall WITHOUT the ramps). Everything is mirrored end to end for the blue side.
//
//  v=1524 F7 ─── F6          P3 ────────── P2          F3 ─── F2     top wall (ramp side)
//         │      │  ramp A   │  platform   │  ramp B   │      │
//         │      F5 ──────── P0 ┬──┬── ┬──┬ P1 ──────── F4     │
//   red   │                     │R │   │B │ dead zones        │   blue
//   end   ┃ low goal              high goals                  ┃ low goal
//         │                                                   │
//   v=0   F0 ──────────────────────────────────────────────── F1    bottom wall
//         u=0                                                 u=3658 mm
//
// The 4 Marks: back the robot into each corner (back against the end wall, side against the side wall)
// and copy the Position from the phone page. Order: red-bottom, blue-bottom, blue-top, red-top.
#pragma once
#include <Arduino.h>

struct MapPoint {
  float x, y;   // Vive units
};

struct MapLine {
  MapPoint a, b;   // two ends (e.g. the two sides of a goal opening)
};

enum Zone { OUTSIDE, FLOOR, RAMP, PLATFORM, DEAD };

struct FieldMap {
  // ---- the 4 Marks (Vive units): robot backed into each corner ----
  MapPoint redBottom;        ///< Mark: red end, bottom wall corner (the long wall without ramps).
  MapPoint blueBottom;       ///< Mark: blue end, bottom wall corner.
  MapPoint blueTop;          ///< Mark: blue end, top wall corner (ramp side).
  MapPoint redTop;           ///< Mark: red end, top wall corner (ramp side).
  float markBackMm;          ///< Robot backed into a corner: end wall -> robot center (mm). Back edge -> Vives.
  float markSideMm;          ///< Robot backed into a corner: side wall -> robot center (mm). Half the robot width.

  // ---- field dimensions (mm, red side; blue is mirrored) ----
  float lengthMm;            ///< Field length, end wall to end wall (mm). Rules: 144 in = 3657.6.
  float widthMm;             ///< Field width, bottom wall to top wall (mm). Rules: 60 in = 1524.
  float rampStartMm;         ///< End wall -> bottom of the ramp, along the top wall (mm). Rules: 16.5 in = 419.1.
  float rampLengthMm;        ///< Ramp length, bottom -> platform (mm). Rules: 37.5 in = 952.5.
  float rampDepthMm;         ///< Ramp/platform depth, top wall -> their floor-side edge (mm). Rules: 19.5 in; measured 20.5 in = 520.7.
  float lowGoalCenterMm;     ///< Bottom wall -> middle of the low goal opening, along the end wall (mm).
  float lowGoalWidthMm;      ///< Low goal opening width (mm). Rules: 5 in = 127.
  float highGoalOffsetMm;    ///< Platform corner (top of the ramp) -> start of the high goal basket, along the edge (mm).
  float highGoalWidthMm;     ///< High goal basket width along the platform edge (mm). Rules: 5 in = 127.
  float deadWidthMm;         ///< Dead zone width along the platform edge, centered on the basket (mm).
  float deadDepthMm;         ///< How far the dead zone sticks out from the platform edge onto the floor (mm).

  // ---- built by begin() (Vive units) ----
  MapPoint floor[8], platform[4], rampA[4], rampB[4], deadRed[4], deadBlue[4];
  MapLine redLow, blueLow, redHigh, blueHigh;

  void begin();                        // once in setup(): build every shape from the Marks + dimensions
  MapPoint toVive(float u, float v);   // field mm -> Vive units (stretched between the 4 Marks)
  Zone zoneAt(float x, float y);       // which part of the field a Vive point is on
  String json();                       // the whole map, for the web page to draw
};

const char* zoneName(Zone z);   // "outside", "floor", "ramp", "platform", "dead"
