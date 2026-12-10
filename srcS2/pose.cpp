#include "pose.h"

// Angle wrapped to -pi..pi, so 179 deg vs -179 deg counts as 2 deg apart, not 358.
static float wrap(float a) {
  while (a > PI) a -= TWO_PI;
  while (a < -PI) a += TWO_PI;
  return a;
}

void Pose::begin() {
  lastL = leftEnc.count();
  lastR = rightEnc.count();
  // one wheel turn rolls pi * diameter; we see countsPerOutputRev / countsDivider edges in that turn
  mmPerCount = PI * wheelDiameterMm / (countsPerOutputRev / countsDivider);
  // Kalman "R": how noisy the Vive pose is. Heading = two Vives' noise across their spacing.
  rPos = sq(viveErrMm * vivePerMm);
  rTheta = sq(viveErrMm * 1.414f / viveSpacingMm);
}

bool Pose::readVives() {
  if (!viveLeft.valid() || !viveRight.valid()) return false;
  float lx = viveLeft.x, ly = viveLeft.y, rx = viveRight.x, ry = viveRight.y;
  viveSpacing = hypot(lx - rx, ly - ry);
  // right -> left points to the robot's left; forward is 90 deg clockwise from that
  viveTheta = wrap(atan2(ly - ry, lx - rx) - turnSign * HALF_PI);
  // the Vives' midpoint is behind the axle: step forward to the robot center
  float forward = viveForwardMm * vivePerMm;
  viveX = (lx + rx) / 2 + forward * cos(viveTheta);
  viveY = (ly + ry) / 2 + forward * sin(viveTheta);
  return true;
}

void Pose::snapToVive() {
  x = viveX;
  y = viveY;
  theta = viveTheta;
  pPos = rPos;
  pTheta = rTheta;
}

void Pose::startCheck() {
  shadowX = viveX;
  shadowY = viveY;
  shadowTheta = viveTheta;
  checkStart = millis();
}

void Pose::update() {
  if (millis() - lastRun < periodMs) return;
  lastRun = millis();

  // ---------------- 1. PREDICT: dead reckoning from the wheels ----------------
  long l = leftEnc.count(), r = rightEnc.count();
  float dL = (l - lastL) * mmPerCount;   // mm each wheel rolled since last time
  float dR = (r - lastR) * mmPerCount;
  lastL = l;
  lastR = r;
  float dsMm = (dL + dR) / 2;                      // center moved (mm)
  float dTheta = turnSign * (dR - dL) / trackMm;   // turned (rad, + = left)
  float ds = dsMm * vivePerMm;                     // mm -> Vive units

  float mid = theta + dTheta / 2;   // average heading during this step
  x += ds * cos(mid);
  y += ds * sin(mid);
  theta = wrap(theta + dTheta);
  if (slipping) {                   // the wheels-only path, to check later whether they agree with the Vives
    float sMid = shadowTheta + dTheta / 2;
    shadowX += ds * cos(sMid);
    shadowY += ds * sin(sMid);
    shadowTheta = wrap(shadowTheta + dTheta);
  }

  // Kalman "Q": the more the wheels move, the less we trust them. The small constant keeps a gentle pull
  // toward the Vive even when standing still.
  pPos += sq(wheelErrMm * vivePerMm) * fabs(dsMm) / 1000 + rPos * 0.01;
  pTheta += sq(radians(wheelErrDeg)) * fabs(dTheta) / TWO_PI + rTheta * 0.01;

  // ---------------- 2. MEASURE: pose from the two Vives ----------------
  viveOk = readVives();
  wheelTurnDeg += degrees(dTheta);   // calibration: wheels' idea of how far we've turned
  if (viveOk) {
    if (haveLastVive) viveTurnDeg += degrees(wrap(viveTheta - lastViveTheta));   // the Vives' idea
    lastViveTheta = viveTheta;
    haveLastVive = true;
  }
  if (viveOk && !valid) {   // very first fix: start there
    snapToVive();
    valid = true;
  } else if (viveOk && slipping) {
    // ---------------- 3a. SLIPPING: follow the Vives ----------------
    snapToVive();
    if (millis() - checkStart >= checkMs) {
      bool agree = hypot(viveX - shadowX, viveY - shadowY) < agreeMm * vivePerMm;   // wheels tracked the Vives?
      if (agree) {
        slipping = false;
        badInARow = 0;
      }
      startCheck();
    }
  } else if (viveOk) {
    // ---------------- 3b. NORMAL: Kalman update, unless the reading is far off ----------------
    float ex = viveX - x, ey = viveY - y;      // Vive minus estimate
    float eTheta = wrap(viveTheta - theta);
    bool farOff = hypot(ex, ey) > slipMm * vivePerMm || fabs(eTheta) > radians(slipDeg);
    if (farOff) {
      badInARow++;                       // once: a Vive glitch, ignore it
      if (badInARow >= slipConfirm) {    // keeps happening: the wheels are wrong
        slipping = true;
        snapToVive();
        startCheck();
      }
    } else {
      badInARow = 0;
      float k = pPos / (pPos + rPos);           // Kalman gain: 0 = trust wheels, 1 = trust Vive
      x += k * ex;
      y += k * ey;
      pPos *= 1 - k;
      float kTheta = pTheta / (pTheta + rTheta);
      theta = wrap(theta + kTheta * eTheta);
      pTheta *= 1 - kTheta;
    }
  }
  // no Vive fix: keep going on the wheels alone (uncertainty keeps growing)

  if (printMs && millis() - lastPrint >= printMs) {
    lastPrint = millis();
    Serial.printf("pose x %.0f y %.0f th %.0f  +-%.0fmm  | vive %s spacing %.0f  | turned wheels %.0f vive %.0f%s\n", x, y,
                  headingDeg(), errMm(), viveOk ? "ok" : "--", viveSpacing, wheelTurnDeg, viveTurnDeg,
                  slipping ? "  | SLIPPING" : "");
  }
}
