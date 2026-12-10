// Web control: the robot makes its own WiFi (open, no password) and serves a phone page.
//   /  page    /cmd?v=..&w=..  drive (% speed, % turn; also ends autonomous)
//   /servo?on=1|0  servo sweep    /claw?closed=1|0  claw    /arm?pos=up|score|down  arm    /auto?on=1|0  autonomous    /goto?x=..&y=..  drive there (/goto alone = stop)    /score?goal=low|high&team=red|blue  score (/score alone = stop)    /beacon    /status
//   /map  field map (JSON)    /status  readouts + the pose for the map (Refresh)
// Every request = 1 WiFi packet for the Top Hat.
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "drive.h"
#include "servo.h"
#include "claw.h"
#include "arm.h"
#include "beacon.h"
#include "pose.h"
#include "field_map.h"
#include "tophat.h"
#include "tof_link.h"
#include "autonomous.h"
#include "go_to.h"
#include "score.h"

struct WebControl {
  DiffDrive& drive;        ///< Drivetrain the page drives.
  TopHat& tophat;          ///< Top Hat (counts packets, gives health).
  Beacon& beacon;          ///< Beacon (frequency readout).
  Pose& pose;              ///< Robot pose (position readout + map).
  FieldMap& field;         ///< Field map (drawn on the page).
  ServoSweep& sweep;       ///< Servo sweep (on/off button).
  Claw& claw;              ///< Claw (close/open button).
  Arm& arm;                ///< Arm (up / score / down buttons).
  TofLink& tof;            ///< ToF distances (readout).
  Autonomous& autonomous;  ///< Autonomous (on/off button).
  GoTo& goTo;              ///< Go to a typed Vive coordinate (Go / Stop).
  Score& score;            ///< Score low / high goal buttons.
  const char* ssid;        ///< WiFi network name (open, no password).
  int channel;             ///< WiFi channel (1-13). Must match ROBOT_WIFI_CHANNEL in srcC3/main.cpp.
  float maxSpeed;          ///< Wheel speed at 100% on the page (counts/s).
  float maxTurn;           ///< Turn rate at 100% on the page (counts/s).
  unsigned long checkMs;   ///< Check for requests every checkMs (ms). Faster slows the Vive.

  WebServer server{80};
  unsigned long lastCheck = 0;

  void begin();      // once in setup(): start WiFi + web server
  void update();     // every loop(): answer requests every checkMs
  String status();     // "beacon,health,x,y,servo,auto,left,front,right" for the page readout
  String poseText();   // "valid,x,y,deg,leftX,leftY,rightX,rightY,zone,slipping,spacing,errMm" for the map
};
