// Full robot program. Every pin and tuning number lives in the block below.
// Hover a setting (e.g. .pin) in VS Code to see what it means. Settings go in the order the .h lists them.
#include <Arduino.h>
#include "drive.h"
#include "servo.h"
#include "claw.h"
#include "arm.h"
#include "beacon.h"
#include "vive.h"
#include "pose.h"
#include "field_map.h"
#include "tophat.h"
#include "tof_link.h"
#include "autonomous.h"
#include "web.h"

// ============================== robot setup ==============================

// Drive (wheel backwards? swap in1/in2)
Motor   leftMotor {.in1 = 25, .in2 = 26, .pwmHz = 1000};
Motor   rightMotor{.in1 = 32, .in2 = 33, .pwmHz = 1000};
Encoder leftEnc   {.motor = leftMotor,  .pin = 34, .minGapUs = 100};
Encoder rightEnc  {.motor = rightMotor, .pin = 35, .minGapUs = 100};
Pid leftPid{.kp = 0.001, .ki = 0, .kd = 0};  // speed surges up/down? lower. Too slow to reach speed? raise
Pid rightPid{.kp = 0.001, .ki = 0, .kd = 0};
DiffDrive drive{.leftMotor = leftMotor, .rightMotor = rightMotor,
                .leftEnc   = leftEnc,   .rightEnc   = rightEnc,
                .leftPid   = leftPid,   .rightPid   = rightPid,
                .controlMs = 50,    .accel      = 2000};

// IR sensor servo + its sweep
ServoMotor irServo{.pin = 4, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
ServoSweep sweep  {.servo = irServo, .startDeg = 270, .endDeg = 50, .degPerS = 240};

// Claw: 2 servos (270 deg) tilt inward to clamp a cube (web button). Pins + angles tuned with the servo test.
ServoMotor clawLeftServo{.pin = 21, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
ServoMotor clawRightServo{.pin = 16, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
Claw claw{.left = clawLeftServo, .right = clawRightServo, .leftOpenDeg = 267, .leftClosedDeg = 222,  // tilts the wrong way? closed on the other side of open
          .rightOpenDeg   = 3,
          .rightClosedDeg = 55};  // right is the left side

// Arm: 1 servo on the chassis swings the claw (3 web buttons), gliding at degPerS so the cube stays put.
ServoMotor armServo{.pin = 17, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
Arm arm{.servo    = armServo,
        .upDeg    = 0,    // claw lifted / stowed (deg). The arm starts here at power-up. Tuned (servo test)
        .scoreDeg = 65,   // claw over a goal to drop the cube (deg)
        .downDeg  = 125,  // claw down at the floor (deg). Tuned (servo test)
        .degPerS  = 90};  // glide speed (deg/s). Cube slips or arm jerks? lower. Too slow? raise

// Sensors
Beacon beacon{.pin = 19, .windowMs = 200, .lo25 = 18, .hi25 = 32, .lo662 = 600, .hi662 = 700, .confirm = 2};

// Vives: two photodiodes at the robot's back corners. Raw readings; `pose` below turns them into x, y, heading.
Vive viveLeft{.pin = 22, .minCoord = 1000, .maxCoord = 8000, .printMs = 500};    // back-left
Vive viveRight{.pin = 23, .minCoord = 1000, .maxCoord = 8000, .printMs = 500};   // back-right

// Pose: wheels predict, Vives correct (Kalman), slipping -> follow the Vives. Fill in the "measured" block; tune the rest only as problems show up.
Pose pose{.viveLeft = viveLeft, .viveRight = viveRight, .leftEnc = leftEnc, .rightEnc = rightEnc,
          // ---- measured ----
          .wheelDiameterMm    = 60,     // drive wheel diameter (mm)
          .countsPerOutputRev = 700,    // encoder spec: counts per gearbox output (wheel) turn (16 per motor turn)
          .countsDivider      = 1,      // measured (motor test "r"): 700 of our edges = 1 wheel turn, so no divide
          .trackMm            = 182.5,  // left tread center -> right tread center (mm)
          .viveSpacingMm      = 175,    // left Vive center -> right Vive center (mm)
          .viveForwardMm      = 0,      // Vives' midpoint -> axle center the robot turns around (mm); 0 = on the axle
          .vivePerMm          = 1.5,    // PLACEHOLDER: Mark distance redBottom->blueBottom (Vive units) / 3570.6 mm
          .turnSign           = 1,      // spin left but the map arrow turns right? -> -1
          // ---- tune only when a problem shows up ----
          .wheelErrMm  = 50,   // wheel drift per 1 m driven (mm). Bigger = trust Vives more. Pose lags/jumps on correction? raise
          .wheelErrDeg = 20,   // wheel heading drift per 360 deg turned (deg). Same idea for the arrow's direction
          .viveErrMm   = 10,   // Vive noise (mm). Bigger = trust wheels more. Robot still but pose jitters? raise
          .slipMm      = 80,   // Vive this far from the estimate (mm) = suspicious. SLIPPING in normal driving? raise. Shoves missed? lower
          .slipDeg     = 15,   // same, for heading (deg)
          .slipConfirm = 3,    // suspicious readings in a row = SLIPPING (fewer = Vive glitch, ignored). Glitches trigger it? raise
          .agreeMm     = 30,   // while slipping: wheels match Vives within this (mm) over checkMs = slip over. Never ends? raise
          .checkMs     = 500,  // while slipping: length of each wheels-vs-Vives comparison (ms)
          .periodMs    = 20,
          .printMs     = 500};

// Field map (Vive units), built from 4 corner Marks + the field's dimensions (mm).
// Lighthouse moved? Re-Mark only the 4 corners (robot backed into each). Picture + field frame: field_map.h.
FieldMap field{
    .redBottom = {1070, 1140}, .blueBottom = {6690, 1140},   // PLACEHOLDERS: tap Mark in each corner
    .blueTop   = {6690, 3260}, .redTop     = {1070, 3260},
    .markBackMm = 44.5, .markSideMm = 88.9,                    // robot backed in: Vives 1.75 in from back, 3.5 in from side
    .lengthMm = 3657.6, .widthMm = 1524,                       // 144 x 60 in (rules)
    .rampStartMm = 419.1, .rampLengthMm = 952.5, .rampDepthMm = 520.7,   // 16.5, 37.5 in (rules), 20.5 in (measured)
    .lowGoalCenterMm = 749.3, .lowGoalWidthMm = 127,           // 29.5 in from bottom wall, 5 in wide
    .highGoalOffsetMm = 76.2, .highGoalWidthMm = 127,          // 3 in from the top of the ramp, 5 in wide
    .deadWidthMm = 203.2, .deadDepthMm = 127};                 // 8 in wide, 5 in out from the platform edge

// ToF distances from the C3 (ESP-NOW) + wall following
TofLink    tof       {.timeoutMs = 500};
Autonomous autonomous{.drive = drive, .tof = tof,
                      .wallMm = 150,         // distance to keep from the right wall (mm)
                      .speed = 350,          // cruise speed, nothing ahead (counts/s)
                      .kp = 2.5,             // steering per mm of wall error. Weaves? lower. Drifts off the wall? raise
                      .maxTurn = 140,        // cap on wall steering (counts/s). Wraps wall ends too wide? raise
                      .frontStartMm = 400,   // front wall closer than this: start slowing + arcing left (mm)
                      .frontStopMm = 120,    // front wall this close: stopped, turning left in place (mm)
                      .cornerTurn = 150,     // left turn at frontStopMm (counts/s). Bigger = tighter corners
                      .noWallMm = 400};      // right ToF sees nothing = wall this far -> firm right curve (mm)

// Top Hat + phone page
TopHat tophat{.sda = 27, .scl = 14, .i2cHz = 40000, .address = 0x28, .periodMs = 500};
WebControl web{.drive = drive, .tophat = tophat, .beacon = beacon, .pose = pose, .field = field, .sweep = sweep, .claw = claw, .arm = arm, .tof = tof, .autonomous = autonomous, .ssid = "Rocinante", .channel = 6, .maxSpeed = 1350, .maxTurn = 1350, .checkMs = 10};

// =========================================================================

void setup() {
  Serial.begin(115200);
  drive.begin();
  web.begin();
  tof.begin();                                    // after web.begin(): ESP-NOW needs WiFi on
  tophat.begin();
  beacon.begin();
  viveLeft.begin();
  viveRight.begin();
  pose.begin();                                   // after drive + Vives
  field.begin();
  irServo.begin();
  sweep.begin();
  clawLeftServo.begin();
  clawRightServo.begin();
  claw.begin();                                   // after its servos: open
  armServo.begin();
  arm.begin();  // after its servo: up
}

void loop() {
  web.update();                                   // phone commands -> drive.set(), sweep + auto on/off
  tof.update();                                   // newest distances from the C3
  autonomous.update();                            // wall follow -> drive.set() (only while ON)
  beacon.update();                                // classify IR frequency
  viveLeft.update();                              // raw Vive readings
  viveRight.update();
  pose.update();                                  // wheels + Vives -> x, y, heading
  sweep.update();                                 // IR servo sweep (only while ON)
  arm.update();                                   // arm glides toward up/down
  tophat.update();                                // 2 Hz: report packets, read health

  if (!tophat.alive()) drive.stop();              // 0 health -> must not move

  drive.update();                                 // PID -> motors
}
