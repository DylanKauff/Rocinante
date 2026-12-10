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
         "," + String(pose.slipping ? 1 : 0) + "," + String((int)pose.viveSpacing) + "," + String((int)pose.errMm());
}

void WebControl::begin() {
  WiFi.softAP(ssid, nullptr, channel);   // open network on `channel`

  // "/" -> the control page
  server.on("/", [this] {
    tophat.countPacket();
    server.send(200, "text/html", PAGE);
  });

  // "/cmd?v=..&w=.." -> drive (v, w in % -100..100), reply with status. Any drive command ends autonomous.
  server.on("/cmd", [this] {
    tophat.countPacket();
    if (autonomous.running()) autonomous.stop();
    if (score.running()) score.stop();
    if (goTo.running()) goTo.stop();
    float v = server.arg("v").toFloat();   // speed %: + forward
    float w = server.arg("w").toFloat();   // turn %: + left
    drive.set(v * maxSpeed / 100.0, w * maxTurn / 100.0);
    server.send(200, "text/plain", status());
  });

  // "/servo?on=1|0" -> Servo sweep on/off, reply with the new state
  server.on("/servo", [this] {
    tophat.countPacket();
    sweep.setEnabled(server.arg("on") == "1");
    server.send(200, "text/plain", sweep.on ? "1" : "0");
  });

  // "/claw?closed=1|0" -> close (grab cube) / open the claw, reply with the new state
  server.on("/claw", [this] {
    tophat.countPacket();
    claw.setClosed(server.arg("closed") == "1");
    server.send(200, "text/plain", claw.closed ? "1" : "0");
  });

  // "/arm?pos=up|score|down" -> arm glides to that position, reply with where it's going
  server.on("/arm", [this] {
    tophat.countPacket();
    String where = server.arg("pos");
    if (where == "up") arm.moveTo(ARM_UP);
    else if (where == "score") arm.moveTo(ARM_SCORE);
    else if (where == "down") arm.moveTo(ARM_DOWN);
    server.send(200, "text/plain", arm.name());
  });

  // "/beacon" -> beacon frequency
  server.on("/beacon", [this] {
    tophat.countPacket();
    server.send(200, "text/plain", String(beacon.freq));
  });

  // "/status" (Refresh) -> "beacon,health,x,y,servo,auto,left,front,right|<pose for the map>"
  server.on("/status", [this] {
    tophat.countPacket();
    server.send(200, "text/plain", status() + "|" + poseText());
  });

  // "/auto?on=1|0" -> autonomous on/off, reply with the new state
  server.on("/auto", [this] {
    tophat.countPacket();
    if (score.running()) score.stop();
    if (goTo.running()) goTo.stop();
    if (server.arg("on") == "1") autonomous.start();
    else autonomous.stop();
    server.send(200, "text/plain", autonomous.running() ? "1" : "0");
  });

  // "/goto?x=..&y=.." -> drive to that Vive coordinate; "/goto" with no x/y -> stop. Reply: what it's doing.
  server.on("/goto", [this] {
    tophat.countPacket();
    if (autonomous.running()) autonomous.stop();
    if (score.running()) score.stop();
    if (server.hasArg("x") && server.hasArg("y")) {
      goTo.start(server.arg("x").toFloat(), server.arg("y").toFloat());
      String reply = "going to (" + server.arg("x") + ", " + server.arg("y") + ")";
      if (!pose.valid) reply += " -- waiting for a Vive fix";
      else reply += ", " + String((int)goTo.distanceMm()) + " mm away";
      server.send(200, "text/plain", reply);
    } else {
      goTo.stop();
      server.send(200, "text/plain", "stopped");
    }
  });

  // "/score?goal=low|high&team=red|blue" -> score in our team's goal of that type; "/score" alone -> stop.
  // Reply: what it's doing.
  server.on("/score", [this] {
    tophat.countPacket();
    if (autonomous.running()) autonomous.stop();
    String g = server.arg("goal");
    bool red = server.arg("team") != "blue";   // red unless the page says blue
    if (g == "low" || g == "high") score.start(g == "low" ? LOW_GOAL : HIGH_GOAL, red);
    else score.stop();
    server.send(200, "text/plain", score.message);
  });

  // "/map" -> the field map, sent once when the page opens
  server.on("/map", [this] {
    tophat.countPacket();
    server.send(200, "application/json", field.json());
  });

  server.begin();
  Serial.print("Connect to WiFi '");
  Serial.print(ssid);
  Serial.print("', then open http://");
  Serial.println(WiFi.softAPIP());
}

void WebControl::update() {
  if (millis() - lastCheck < checkMs) return;   // only every checkMs: polling slows the Vive
  lastCheck = millis();
  server.handleClient();
}
