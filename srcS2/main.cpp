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
#include "go_to.h"
#include "score.h"
#include "web.h"

// ============================== robot setup ==============================

// Drive (wheel backwards? swap in1/in2)
Motor   leftMotor {.in1 = 25, .in2 = 26, .pwmHz = 1000};
Motor   rightMotor{.in1 = 32, .in2 = 33, .pwmHz = 1000};
Encoder leftEnc   {.motor = leftMotor,  .pin = 34, .minGapUs = 100};
Encoder rightEnc  {.motor = rightMotor, .pin = 35, .minGapUs = 100};
Pid leftPid{.kp = 0.00035, .ki = 0, .kd = 0};  // speed surges up/down? lower. Too slow to reach speed? raise
Pid rightPid{.kp = 0.00035, .ki = 0, .kd = 0};
DiffDrive drive{.leftMotor = leftMotor, .rightMotor = rightMotor,
                .leftEnc   = leftEnc,   .rightEnc   = rightEnc,
                .leftPid   = leftPid,   .rightPid   = rightPid,
                .controlMs = 50,
                .printMs   = 200};   // print target vs real wheel speed (counts/s) every 200 ms. 0 = off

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
          .trackMm            = 274,    // EFFECTIVE track (mm): 182.5 real x ~1.5 for the front wheels skidding. Calibrate:
                                        // spin 360 under the Vive, pose print "turned wheels A vive B" -> trackMm x A/B
          .viveSpacingMm      = 175,    // left Vive center -> right Vive center (mm)
          .viveForwardMm      = 44,     // Vives' midpoint -> point the robot pivots around (mm). Skid: between the rear axle (0)
                                        // and front wheels (88.9). Spin + Refresh: map dot circles? adjust until it stays put
          .vivePerMm          = 1.5,    // measured: 900 mm = ~1350 Vive units
          .turnSign           = 1,      // spin left but the map arrow turns right? -> -1
          // ---- tune only when a problem shows up ----
          .wheelErrMm  = 50,   // wheel drift per 1 m driven (mm). Bigger = trust Vives more. Pose lags/jumps on correction? raise
          .wheelErrDeg = 60,   // wheel heading drift per 360 deg turned (deg). Same idea for the arrow's direction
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
    .redBottom = {6200, 4750}, .blueBottom = {1750, 4750},   
    .blueTop   = {1750, 2700}, .redTop     = {6200, 2700},
    .markBackMm = 88.5, .markSideMm = 88.9,                    // robot backed in: pivot 1.75 in + viveForwardMm from back, 3.5 in from side
    .lengthMm = 3657.6, .widthMm = 1524,                       // 144 x 60 in (rules)
    .rampStartMm = 419.1, .rampLengthMm = 952.5, .rampDepthMm = 520.7,   // 16.5, 37.5 in (rules), 20.5 in (measured)
    .lowGoalCenterMm = 749.3, .lowGoalWidthMm = 127,           // 29.5 in from bottom wall, 5 in wide
    .highGoalOffsetMm = 76.2, .highGoalWidthMm = 127,          // 3 in from the top of the ramp, 5 in wide
    .deadWidthMm = 203.2, .deadDepthMm = 127};                 // 8 in wide, 5 in out from the platform edge

// ToF distances from the C3 (ESP-NOW) + wall following
TofLink    tof       {.timeoutMs = 500};
Autonomous autonomous{.drive = drive, .tof = tof,
                      .wallMm       = 150,   // distance to keep from the right wall (mm)
                      .speed        = 2000,  // cruise speed, nothing ahead (counts/s)
                      .kp           = 6,     // was 3 // steering per mm of wall error. Weaves? lower. Drifts off the wall? raise
                      .maxTurn      = 2000,  // cap on wall steering (counts/s). Wraps wall ends too wide? raise
                      .frontStartMm = 170,   // front wall closer than this: start slowing + arcing left (mm)
                      .frontStopMm  = 140,   // front wall this close: stopped, turning left in place (mm)
                      .cornerTurn   = 1500,  // left turn at frontStopMm (counts/s). Bigger = tighter corners
                      .noWallMm     = 400};  // right ToF sees nothing = wall this far -> firm right curve (mm)

// Go to a Vive coordinate typed on the web page (uses the pose above)
GoTo goTo{.drive = drive, .pose = pose, .tof = tof, .wall = autonomous,
          .speed    = 2000,  // forward speed far from the target (counts/s)
          .turnGain = 15,     // turn per degree off target (counts/s per deg). Wiggles? lower. Turns lazily? raise
          .maxTurn  = 1500,  // cap on turning (counts/s). Skid steer needs more push to turn. Turns stall? raise
          .aimDeg   = 15,    // turn in place first until facing the target within this, then drive straight (deg).
                             // Overshoots the aim back and forth? raise, or lower maxTurn
          .slowMm   = 500,   // start slowing this far from the target (mm)
          .arriveMm = 150,
          // obstacles (Bug 2): front ToF sees something -> walk around it with the wall following, keeping it on the right
          .obstacleMm    = 250,     // front ToF closer than this while driving = obstacle (mm). 0 = off. False alarms? lower
          .leaveLineMm   = 80,      // back within this of the straight line to the target (mm) ...
          .leaveCloserMm = 150,     // ... and this much closer than where it hit = leave the obstacle (mm)
          .followMs      = 20000};  // following an obstacle longer than this = give up, stop (ms)  // this close = arrived, stop (mm). Roughly there is enough. Circles the target? raise

// Score: web buttons + team (always our color). Low: line up, straight in. High: wall-follow up our ramp, drop over the edge
Score score{.drive = drive, .pose = pose, .goTo = goTo, .wall = autonomous, .field = field, .arm = arm, .claw = claw, .tof = tof,
            .redLowSpot    = {5680, 3800},   // red low goal: Go-to here, face the wall, drive straight in (Vive units)
            .blueLowSpot   = {2270, 3800},   // PLACEHOLDER (red spot mirrored): read it on the field like the red one
            .startArriveMm = 50,     // must reach the low goal spot within this (mm): lined up with the opening.
                                     // Circles the start point / gives up there? raise
            .rampBottomMm  = 200,    // high goal: wait this far before the foot of our ramp (mm), then face up it
            .platformInMm  = 250,    // high goal: spot on the platform beside the basket, this far in from the edge (mm).
                                     // Climbing stops once it's as far up the ramp as this spot
            .alignDeg      = 6,      // facing the goal within this = lined up (deg)
            .alignTurn     = 600,    // max turn while squaring / driving in (counts/s). Squaring stalls? raise
            .holdGain      = 15,     // turn per degree off (counts/s per deg). Weaves driving in? lower
            .squareMs      = 3000,   // give up squaring after this and drive in anyway (ms)
            .pauseMs       = 300,    // stand still after squaring, then re-check the heading (ms)
            .driveSpeed    = 800,    // speed driving straight in (counts/s)
            .lowContactMm  = 200,    // BACKUP (ToF sees nothing): robot center -> goal opening, claw at the low goal (mm)
            .highContactMm = 200,    // PLACEHOLDER: robot center -> platform edge, arm DOWN with the claw over the basket
                                     // (mm). Robot on the platform, creeping toward the edge. Too small = drives off it!
            .lowTofMm      = 10,     // drive in until the front ToF reads this (mm): basically touching. The VL53L0X can't
                                     // measure under ~30, so it really stops when the reading drops out at the wall,
                                     // or after driveInMs pushing against it. 0 = use Vive
            .highTofMm     = 0,      // high goal: front ToF reading at the basket (mm). 0 = use Vive (highContactMm)
            .driveInMs     = 3000,   // drive in at most this long (ms): pressed against the goal = there
            .settleMs      = 400,    // pause after the arm arrives and after the claw opens (ms)
            .backMm        = 150,    // back out this far after dropping (mm)
            .backSpeed     = 450,    // backing speed (counts/s)
            .stepMs        = 15000}; // a navigation step longer than this = give up, stop (ms) // a navigation step longer than this = give up, stop (ms)

// Top Hat + phone page
TopHat tophat{.sda = 27, .scl = 14, .i2cHz = 20000, .address = 0x28, .periodMs = 500};
WebControl web{.drive = drive, .tophat = tophat, .beacon = beacon, .pose = pose, .field = field, .sweep = sweep, .claw = claw, .arm = arm, .tof = tof, .autonomous = autonomous, .goTo = goTo, .score = score, .ssid = "Rocinante", .channel = 6, .maxSpeed = 2700, .maxTurn = 2000, .checkMs = 10};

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
  score.update();                                 // scoring sequence (only while scoring; uses goTo)
  goTo.update();                                  // drive to the typed coordinate -> drive.set() (only while going)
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
