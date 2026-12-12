// Full robot program. Every pin and tuning number lives in the block below.
// Hover a setting (e.g. .pin) in VS Code to see what it means. Settings go in the order the .h lists them.
#include <Arduino.h>
#include "actuators/drive.h"
#include "actuators/servo.h"
#include "actuators/claw.h"
#include "actuators/arm.h"
#include "sensors/beacon.h"
#include "sensors/vive.h"
#include "location/pose.h"
#include "location/field_map.h"
#include "comms/tophat.h"
#include "sensors/c3_link.h"
#include "behaviors/wall_follow.h"
#include "behaviors/go_to.h"
#include "behaviors/score.h"
#include "comms/web.h"
#include "shared/packets.h"   // ROBOT_SSID, ROBOT_WIFI_CHANNEL (same file as the C3)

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
// (wired to the C3 now: back-left on C3 GPIO 0, back-right on C3 GPIO 1; it sends them over ESP-NOW)
Vive viveLeft{.left = true, .minCoord = 1000, .maxCoord = 8000, .printMs = 500};    // back-left
Vive viveRight{.left = false, .minCoord = 1000, .maxCoord = 8000, .printMs = 500};  // back-right

// Pose: straight from the two Vives (no wheels, no filter blending): position + heading
Pose pose{.viveLeft = viveLeft, .viveRight = viveRight,
          .viveForwardMm = 44,    // Vives' midpoint -> point the robot pivots around (mm). Spin in place + Refresh:
                                  // the map dot circles? adjust until it stays put
          .vivePerMm     = 1.5,   // measured: 900 mm = ~1350 Vive units
          .turnSign      = 1,     // spin left but the map arrow turns right? -> -1
          .printMs       = 500};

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
                      .wallMm       = 125,   // distance to keep from the right wall (mm)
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
          .turnGain = 15,    // turn per degree off target (counts/s per deg). Wiggles? lower. Turns lazily? raise
          .maxTurn  = 1500,  // cap on turning (counts/s). Skid steer needs more push to turn. Turns stall? raise
          .aimDeg   = 20,    // turn in place first until facing the target within this, then drive straight (deg).
                             // Overshoots the aim back and forth? raise, or lower maxTurn
          .arriveMm = 25,   // this close to the target (or the end of the line) = arrived, stop (mm)
          .lookaheadMm = 150,  // follow the line by aiming this far ahead on it (mm). Weaves across it? raise.
                               // Gets back onto the line too slowly? lower
          // obstacles (Bug 2): front ToF sees something -> walk around it with the wall following, keeping it on the right
          .obstacleMm    = 250,     // front ToF closer than this while driving = obstacle (mm). 0 = off. False alarms? lower
          .leaveLineMm   = 80,      // back within this of the straight line to the target (mm) ...
          .leaveCloserMm = 150,     // ... and this much closer than where it hit = leave the obstacle (mm)
          .followMs      = 20000};  // following an obstacle longer than this = give up, stop (ms)

// Score: web buttons + team (always our color). Low: A, B, into the wall. High: wall follow to our x, turn left, drive in
Score score{.drive = drive, .pose = pose, .goTo = goTo, .wall = autonomous, .field = field, .arm = arm, .claw = claw, .tof = tof, .beacon = beacon,
            // drives with Go-to's settings above: tune Go-to first
            // ---- low goal: Go-to A, Go-to B at 2/3 speed (lines up), 3 s straight into the wall, arm score, claw half ----
            .redLowA  = {5270, 3900},  // PLACEHOLDER: red low goal, A = out in front of the goal (Vive units)
            .redLowB  = {5680, 3900},  // PLACEHOLDER: red low goal, B = close to it, straight line from A into it
            .blueLowA = {2400, 3900},  // PLACEHOLDER: blue low goal, A
            .blueLowB = {2000, 3900},  // PLACEHOLDER: blue low goal, B
            // ---- high goal: wall follow until x crosses ours (y below highMaxY), turn left to face away from the wall,
            //      arm down, 3 s straight forward, claw open ----
            .highRedX      = 4428,   // red team: stop wall following when x crosses this (Vive units)
            .highBlueX     = 3278,   // blue team: same
            .highMaxY      = 3900,   // ... only while y is smaller than this (Vive units)
            // ---- face beacon / beacon + score: turn left until the beacon reads, then turn back right ----
            .beaconBackMs  = 400};   // TUNE: turn back this long (ms). Still past the beacon: raise. Turned back too far: lower

// Top Hat + phone page
TopHat tophat{.sda = 27, .scl = 14, .i2cHz = 20000, .address = 0x28, .periodMs = 500};
WebControl web{.drive = drive, .tophat = tophat, .beacon = beacon, .pose = pose, .field = field, .sweep = sweep, .claw = claw, .arm = arm, .tof = tof, .autonomous = autonomous, .goTo = goTo, .score = score, .ssid = ROBOT_SSID, .channel = ROBOT_WIFI_CHANNEL, .maxSpeed = 2700, .maxTurn = 2000, .checkMs = 20};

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
  // DIAGNOSTIC: slowest loop each second (ms). Big = something is hogging the robot (web waits that long)
  static unsigned long loopStart = 0, slowest = 0, lastLoopPrint = 0;
  unsigned long now = millis();
  if (loopStart && now - loopStart > slowest) slowest = now - loopStart;
  loopStart = now;
  if (now - lastLoopPrint >= 1000) {
    Serial.printf("loop  slowest %lu ms\n", slowest);
    slowest = 0;
    lastLoopPrint = now;
  }

  web.update();                                   // phone commands -> drive.set(), sweep + auto on/off
  tof.update();                                   // newest distances from the C3
  autonomous.update();                            // wall follow -> drive.set() (only while ON)
  score.update();                                 // scoring sequence (only while scoring; uses goTo)
  goTo.update();                                  // drive to the typed coordinate -> drive.set() (only while going)
  beacon.update();                                // classify IR frequency
  viveLeft.update();                              // raw Vive readings
  viveRight.update();
  pose.update();                                  // Vives -> x, y, heading
  sweep.update();                                 // IR servo sweep (only while ON)
  arm.update();                                   // arm glides toward up/down
  tophat.update();                                // 2 Hz: report packets, read health

  if (!tophat.alive()) drive.stop();              // 0 health -> must not move

  drive.update();                                 // PID -> motors
}
