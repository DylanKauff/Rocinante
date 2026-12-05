// Full robot program. Every pin and tuning number lives in the block below.
// Hover a setting (e.g. .pin) in VS Code to see what it means. Settings go in the order the .h lists them.
#include <Arduino.h>
#include "drive.h"
#include "servo.h"
#include "beacon.h"
#include "vive.h"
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
Pid     leftPid   {.kp = 10, .ki = 0, .kd = 0};
Pid     rightPid  {.kp = 10, .ki = 0, .kd = 0};
DiffDrive drive{.leftMotor = leftMotor, .rightMotor = rightMotor,
                .leftEnc   = leftEnc,   .rightEnc   = rightEnc,
                .leftPid   = leftPid,   .rightPid   = rightPid,
                .controlMs = 20};

// IR sensor servo + its sweep
ServoMotor irServo{.pin = 22, .rangeDeg = 270, .minUs = 500, .maxUs = 2500, .freqHz = 50};
ServoSweep sweep  {.servo = irServo, .startDeg = 270, .endDeg = 50, .degPerS = 240};

// Sensors
Beacon beacon{.pin = 19, .windowMs = 200, .lo25 = 20, .hi25 = 30, .lo662 = 600, .hi662 = 700, .confirm = 3};
Vive   vive  {.pin = 23, .minCoord = 1000, .maxCoord = 8000, .printMs = 200};

// ToF distances from the C3 (ESP-NOW) + wall following
TofLink    tof       {.timeoutMs = 500};
Autonomous autonomous{.drive = drive, .tof = tof, .wallMm = 150, .cornerMm = 200,
                      .speed = 600, .kp = 3, .maxTurn = 400, .spinTurn = 500};

// Top Hat + phone page
TopHat tophat{.sda = 27, .scl = 14, .i2cHz = 40000, .address = 0x28, .periodMs = 500};
WebControl web{.drive = drive, .tophat = tophat, .beacon = beacon, .vive = vive, .sweep = sweep,
                .tof = tof, .autonomous = autonomous, .ssid = "Rocinante", .channel = 1,
                .maxSpeed = 1350, .maxTurn = 1350, .checkMs = 10};

// =========================================================================

void setup() {
  Serial.begin(115200);
  drive.begin();
  web.begin();
  tof.begin();                                    // after web.begin(): ESP-NOW needs WiFi on
  tophat.begin();
  beacon.begin();
  vive.begin();
  irServo.begin();
  sweep.begin();
}

void loop() {
  web.update();                                   // phone commands -> drive.set(), sweep + auto on/off
  tof.update();                                   // newest distances from the C3
  autonomous.update();                            // wall follow -> drive.set() (only while ON)
  beacon.update();                                // classify IR frequency
  vive.update();                                  // position on the field
  sweep.update();                                 // IR servo sweep (only while ON)
  tophat.update();                                // 2 Hz: report packets, read health

  if (!tophat.alive()) drive.stop();              // 0 health -> must not move

  drive.update();                                 // PID -> motors
}
