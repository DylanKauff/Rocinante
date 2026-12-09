#include "field_map.h"

// Field mm -> Vive units. The 4 Marks sit at known field spots (backed into the corners), so a point's position
// between them (s, t = 0..1) is the same fraction in Vive units: blend the 4 Marks by s and t. This also absorbs a
// rotated, stretched or slightly skewed Vive frame.
MapPoint FieldMap::toVive(float u, float v) {
  float s = (u - markBackMm) / (lengthMm - 2 * markBackMm);   // 0 = red-end Marks, 1 = blue-end Marks
  float t = (v - markSideMm) / (widthMm - 2 * markSideMm);    // 0 = bottom Marks,  1 = top Marks
  float a = (1 - s) * (1 - t), b = s * (1 - t), c = s * t, d = (1 - s) * t;   // weight of each Mark
  return {a * redBottom.x + b * blueBottom.x + c * blueTop.x + d * redTop.x,
          a * redBottom.y + b * blueBottom.y + c * blueTop.y + d * redTop.y};
}

void FieldMap::begin() {
  float L = lengthMm, W = widthMm;
  float edge = W - rampDepthMm;                  // v of the ramps' + platform's floor-side edge
  float rampEnd = rampStartMm + rampLengthMm;    // u where the red ramp meets the platform

  // floor outline F0..F7 (picture in field_map.h)
  float fu[8] = {0, L, L, L - rampStartMm, L - rampStartMm, rampStartMm, rampStartMm, 0};
  float fv[8] = {0, 0, W, W, edge, edge, W, W};
  for (int i = 0; i < 8; i++) floor[i] = toVive(fu[i], fv[i]);

  // platform P0..P3: between the two ramps
  platform[0] = toVive(rampEnd, edge);
  platform[1] = toVive(L - rampEnd, edge);
  platform[2] = toVive(L - rampEnd, W);
  platform[3] = toVive(rampEnd, W);

  // ramps: 2 floor corners + 2 platform corners each
  rampA[0] = floor[5];    rampA[1] = platform[0]; rampA[2] = platform[3]; rampA[3] = floor[6];
  rampB[0] = platform[1]; rampB[1] = floor[4];    rampB[2] = floor[3];    rampB[3] = platform[2];

  // low goals: openings in the end walls
  float lo = lowGoalCenterMm - lowGoalWidthMm / 2, hi = lowGoalCenterMm + lowGoalWidthMm / 2;
  redLow  = {toVive(0, lo), toVive(0, hi)};
  blueLow = {toVive(L, lo), toVive(L, hi)};

  // high goals: baskets along the platform edge, highGoalOffsetMm in from the top of each ramp
  float g0 = rampEnd + highGoalOffsetMm, g1 = g0 + highGoalWidthMm;
  redHigh  = {toVive(g0, edge), toVive(g1, edge)};
  blueHigh = {toVive(L - g1, edge), toVive(L - g0, edge)};

  // dead zones: centered on each basket, sticking out from the platform edge onto the floor
  float mid = (g0 + g1) / 2, d0 = mid - deadWidthMm / 2, d1 = mid + deadWidthMm / 2, out = edge - deadDepthMm;
  deadRed[0]  = toVive(d0, out);     deadRed[1]  = toVive(d1, out);
  deadRed[2]  = toVive(d1, edge);    deadRed[3]  = toVive(d0, edge);
  deadBlue[0] = toVive(L - d1, out); deadBlue[1] = toVive(L - d0, out);
  deadBlue[2] = toVive(L - d0, edge); deadBlue[3] = toVive(L - d1, edge);
}

// Is (x, y) inside the polygon? Shoot a ray to the right and count how many edges it crosses: odd = inside.
static bool inside(const MapPoint* poly, int n, float x, float y) {
  bool in = false;
  for (int i = 0, j = n - 1; i < n; j = i++) {
    const MapPoint &a = poly[i], &b = poly[j];
    bool spansY = (a.y > y) != (b.y > y);                             // this edge crosses height y
    if (spansY && x < a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y))   // ... to the right of x
      in = !in;
  }
  return in;
}

Zone FieldMap::zoneAt(float x, float y) {
  if (inside(platform, 4, x, y)) return PLATFORM;
  if (inside(deadRed, 4, x, y) || inside(deadBlue, 4, x, y)) return DEAD;
  if (inside(rampA, 4, x, y) || inside(rampB, 4, x, y)) return RAMP;
  if (inside(floor, 8, x, y)) return FLOOR;
  return OUTSIDE;
}

const char* zoneName(Zone z) {
  switch (z) {
    case FLOOR:    return "floor";
    case RAMP:     return "ramp";
    case PLATFORM: return "platform";
    case DEAD:     return "dead";
    default:       return "outside";
  }
}

// ---------------- JSON for the web page ----------------

// [[x,y],[x,y],...]
static String points(const MapPoint* p, int n) {
  String s = "[";
  for (int i = 0; i < n; i++) s += String(i ? "," : "") + "[" + String((int)p[i].x) + "," + String((int)p[i].y) + "]";
  return s + "]";
}

// ["name",x1,y1,x2,y2]
static String goal(const char* name, MapLine g) {
  return "[\"" + String(name) + "\"," + String((int)g.a.x) + "," + String((int)g.a.y) + "," + String((int)g.b.x) +
         "," + String((int)g.b.y) + "]";
}

String FieldMap::json() {
  return "{\"floor\":" + points(floor, 8) + ",\"platform\":" + points(platform, 4) +
         ",\"ramps\":[" + points(rampA, 4) + "," + points(rampB, 4) + "]" +
         ",\"dead\":[" + points(deadRed, 4) + "," + points(deadBlue, 4) + "]" +
         ",\"goals\":[" + goal("red low", redLow) + "," + goal("blue low", blueLow) + "," +
         goal("red high", redHigh) + "," + goal("blue high", blueHigh) + "]}";
}
