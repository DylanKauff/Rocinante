// Web control: the robot makes its own WiFi (open, no password) and serves a phone page.
// The page (http, port 80) is loaded ONCE. After that every button / drive command goes over ONE WebSocket
// (port 81) that stays open: no new connection per command, so commands arrive right away.
//
// Messages, page -> robot (text, words separated by spaces). The robot answers on the same socket:
//   cmd V W              drive (V, W in % -100..100; + = forward / left). Ends autonomous / Go-to / Score
//                                                               -> "status <beacon,health,x,y,servo,auto,L,F,R>"
//   status               readouts + pose for the map (Refresh)  -> "status <readouts>|<pose>"
//   servo 1|0            servo sweep on / off                   -> "servo 1|0"
//   claw 1|0             close (grab) / open                    -> "claw 1|0"
//   arm up|score|down    arm position                           -> "arm up|score|down"
//   auto 1|0             autonomous on / off                    -> "auto 1|0"
//   goto X Y             drive to that Vive coordinate ("goto" alone = stop) -> "goto <what it's doing>"
//   score low|high red|blue    score in our goal ("score" alone = stop)       -> "score <what it's doing>"
//   score face red|blue        turn until the beacon reads anything, stop
//   score beacon red|blue      turn until 25 Hz, then score the low goal
//   map                  field map, once when the page opens   -> "map <json>"
// Every message = 1 WiFi packet for the Top Hat. The page closes / the phone drops off -> manual driving stops.
//
// The network is only checked every checkMs, so it can't crowd out the Vive (network code briefly holds off
// interrupts; checked too often, the Vive's pulse timing gets disturbed and x / y scramble).
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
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
  unsigned long checkMs;   ///< Check the network every checkMs (ms). More often disturbs the Vive. Vive scrambles? raise

  WebServer server{80};        // serves the page once
  WebSocketsServer ws{81};     // every command after that
  unsigned long lastCheck = 0;
  int msgCount = 0;                // DIAGNOSTIC: messages this second
  unsigned long lastMsgPrint = 0;

  void begin();      // once in setup(): start WiFi, web server, WebSocket
  void update();     // every loop(): every checkMs, answer the page + read WebSocket messages
  String handle(const String& msg);   // one message from the page -> do it, return the reply ("" = none)
  String status();     // "beacon,health,x,y,servo,auto,left,front,right" for the page readout
  String poseText();   // "valid,x,y,deg,leftX,leftY,rightX,rightY,zone,slipping,spacing,errMm" for the map
};
