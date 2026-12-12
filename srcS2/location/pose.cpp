#include "pose.h"

const unsigned long HOLD_MS = 500;   // a Vive gone this long = pose not valid

void Pose::update() {
  if (viveLeft.valid() && viveRight.valid()) {
    float lx = viveLeft.x, ly = viveLeft.y, rx = viveRight.x, ry = viveRight.y;
    viveSpacing = hypot(lx - rx, ly - ry);
    // right -> left points to the robot's left; forward is 90 deg clockwise from that
    float a = atan2(ly - ry, lx - rx) - turnSign * HALF_PI;
    theta = atan2(sin(a), cos(a));   // wrap to -pi..pi
    // the Vives' midpoint is behind the turning point: step forward to it
    float forward = viveForwardMm * vivePerMm;
    x = (lx + rx) / 2 + forward * cos(theta);
    y = (ly + ry) / 2 + forward * sin(theta);
    valid = true;
    lastSeen = millis();
  } else if (valid && millis() - lastSeen > HOLD_MS) {
    valid = false;   // lost a Vive for too long: don't trust the old pose
  }

  if (printMs && millis() - lastPrint >= printMs) {
    lastPrint = millis();
    Serial.printf("pose x %.0f y %.0f th %.0f  | spacing %.0f%s\n", x, y, headingDeg(), viveSpacing,
                  valid ? "" : "  | NO VIVE");
  }
}
