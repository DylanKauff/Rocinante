#include <WiFi.h>
#include "web.h"
#include "web_page.h"

String WebControl::status() {
  int x = pose.valid ? (int)pose.x : 0, y = pose.valid ? (int)pose.y : 0;
  return String(beacon.freq) + "," + String(tophat.health) + "," + String(x) + "," + String(y) + "," +
         String(sweep.on ? 1 : 0) + "," + String(autonomous.running() ? 1 : 0) + "," + String(tof.left) + "," +
         String(tof.front) + "," + String(tof.right);
}

String WebControl::poseText() {
  return String(pose.valid ? 1 : 0) + "," + String((int)pose.x) + "," + String((int)pose.y) + "," +
         String((int)pose.headingDeg()) + "," + String(pose.viveLeft.x) + "," + String(pose.viveLeft.y) + "," +
         String(pose.viveRight.x) + "," + String(pose.viveRight.y) + "," + zoneName(field.zoneAt(pose.x, pose.y)) +
         ",0," + String((int)pose.viveSpacing) + ",0";   // (old slipping / error fields: always 0 now)
}

String WebControl::handle(const String& msg) {
  // notes from the network task (start with '_'), not commands from the page
  if (msg == "_gone") {   // the page closed / the phone dropped off: stop manual driving (auto modes keep going)
    if (!autonomous.running() && !goTo.running() && !score.running()) drive.stop();
    return "";
  }

  tophat.countPacket();   // every message from the page = 1 packet
  msgCount++;             // DIAGNOSTIC: messages per second

  // split "word rest": e.g. "cmd 50 -20" -> word "cmd", rest "50 -20"
  int sp = msg.indexOf(' ');
  String word = sp < 0 ? msg : msg.substring(0, sp);
  String rest = sp < 0 ? "" : msg.substring(sp + 1);

  if (word == "cmd") {   // drive: any drive command ends autonomous / Go-to / Score
    if (autonomous.running()) autonomous.stop();
    if (score.running()) score.stop();
    if (goTo.running()) goTo.stop();
    float v = 0, w = 0;   // speed %, turn % (+ = forward / left)
    sscanf(rest.c_str(), "%f %f", &v, &w);
    drive.set(v * maxSpeed / 100.0, w * maxTurn / 100.0);
    return "status " + status();
  }
  if (word == "status") return "status " + status() + "|" + poseText();
  if (word == "servo") {
    sweep.setEnabled(rest == "1");
    return String("servo ") + (sweep.on ? "1" : "0");
  }
  if (word == "claw") {
    claw.setClosed(rest == "1");
    return String("claw ") + (claw.closed ? "1" : "0");
  }
  if (word == "arm") {
    if (rest == "up") arm.moveTo(ARM_UP);
    else if (rest == "score") arm.moveTo(ARM_SCORE);
    else if (rest == "down") arm.moveTo(ARM_DOWN);
    return String("arm ") + arm.name();
  }
  if (word == "auto") {
    if (score.running()) score.stop();
    if (goTo.running()) goTo.stop();
    if (rest == "1") autonomous.start();
    else autonomous.stop();
    return String("auto ") + (autonomous.running() ? "1" : "0");
  }
  if (word == "goto") {   // "goto X Y" = go there, "goto" alone = stop
    if (autonomous.running()) autonomous.stop();
    if (score.running()) score.stop();
    float x = 0, y = 0;
    if (sscanf(rest.c_str(), "%f %f", &x, &y) == 2) {
      goTo.start(x, y);
      String reply = "goto going to (" + String((int)x) + ", " + String((int)y) + ")";
      if (!pose.valid) reply += " -- waiting for a Vive fix";
      else reply += ", " + String((int)goTo.distanceMm()) + " mm away";
      return reply;
    }
    goTo.stop();
    return "goto stopped";
  }
  if (word == "score") {   // "score low red" / "score high blue" = go, "score" alone = stop
    if (autonomous.running()) autonomous.stop();
    int sp2 = rest.indexOf(' ');
    String g = sp2 < 0 ? rest : rest.substring(0, sp2);
    bool red = !rest.endsWith("blue");   // red unless the page says blue
    if (g == "low") score.start(LOW_GOAL, red);
    else if (g == "high") score.start(HIGH_GOAL, red);
    else if (g == "face") score.start(FACE_BEACON, red);         // turn until the beacon is seen
    else if (g == "beacon") score.start(BEACON_LOW_GOAL, red);   // turn 360, then low goal
    else if (g == "auto") score.start(AUTO_LOW_GOAL, red);       // grab the cube at A, then low goal
    else score.stop();
    return "score " + score.message;
  }
  if (word == "map") return "map " + field.json();
  return "";   // unknown: no reply
}

void WebControl::begin() {
  WiFi.softAP(ssid, nullptr, channel);   // open network on `channel`

  // "/" -> the control page (loaded once; everything after that goes over the WebSocket)
  server.on("/", [this] {
    tophat.countPacket();
    server.send(200, "text/html", PAGE);
  });
  server.begin();

  ws.begin();
  ws.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_TEXT) {
      String reply = handle(String((const char*)payload));   // payload ends with a 0, so it reads as text
      if (reply.length()) ws.sendTXT(num, reply);
    } else if (type == WStype_DISCONNECTED) {
      handle("_gone");   // the page closed: stop manual driving
    }
  });
  // ping the page every 2 s; no answer to 2 pings in a row (phone locked, out of range) -> disconnected
  ws.enableHeartbeat(2000, 1500, 2);

  Serial.print("Connect to WiFi '");
  Serial.print(ssid);
  Serial.print("', then open http://");
  Serial.println(WiFi.softAPIP());
}

void WebControl::update() {
  if (millis() - lastCheck < checkMs) return;   // only every checkMs
  lastCheck = millis();
  if (millis() - lastMsgPrint >= 1000) {   // DIAGNOSTIC: how many page messages reached the robot
    Serial.printf("web  messages/s %d  pages connected %d\n", msgCount, ws.connectedClients());
    msgCount = 0;
    lastMsgPrint = millis();
  }
  server.handleClient();   // the page itself (only when it's being loaded)
  ws.loop();               // WebSocket messages
}
