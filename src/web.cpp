// WiFi + webpage to drive the robot (4.2.3) and show the beacon (4.2.4).
// TODO:
//  - Start WiFi (AP mode: WiFi.softAP(SSID, PASS)) and server.begin(); "/" serves PAGE.
//  - "/cmd?v=..&w=.." calls driveSet(v, w); "/auto" and "/manual" call autoStart() / autoStop().
//  - "/beacon" returns beaconFrequency(). Final project: every packet costs stamina,
//    so only send from the page when a slider actually changes.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "web.h"
#include "motion/drive.h"
#include "auto.h"
#include "beacon.h"

static const char* SSID = "Rocinante";
static const char* PASS = "changeme123";   // 8+ characters

static WebServer server(80);

static const char PAGE[] = R"(
<!DOCTYPE html><html><body>
<h2>Rocinante</h2>
<!-- TODO: speed + turn sliders, fetch('/cmd?v=..&w=..'), auto/manual buttons, show beacon -->
</body></html>
)";

void webSetup() {
  // TODO
}

void webUpdate() {
  server.handleClient();
}
