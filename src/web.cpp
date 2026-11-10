// WiFi + webpage to drive the robot (4.2.3) and show the beacon (4.2.4).
// TODO:
//  - Start WiFi (AP mode: WiFi.softAP(SSID, PASS)) and server.begin().
//  - "/" serves PAGE; "/cmd?v=..&w=.." sets target[] (left = v - w, right = v + w).
//  - Add "/beacon" that returns beaconFrequency() so the page can display it.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "web.h"
#include "beacon.h"

static const char* SSID = "Clank-Spank";
static const char* PASS = "changeme123";   // 8+ characters

static WebServer server(80);
static float target[2] = {0, 0};

static const char PAGE[] = R"(
<!DOCTYPE html><html><body>
<h2>Clank-Spank</h2>
<!-- TODO: speed + turn sliders, fetch('/cmd?v=..&w=..'), show beacon -->
</body></html>
)";

void webSetup() {
  // TODO
}

void webUpdate() {
  server.handleClient();
}

float webTargetSpeed(Wheel w) {
  return target[w];
}
