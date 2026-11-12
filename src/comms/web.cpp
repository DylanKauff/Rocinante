// Web control: ESP32 makes its own WiFi (AP mode) and serves a page; URLs below drive the robot.
//   /  page    /cmd?v=..&w=..  drive (% speed, % turn)    /auto  /manual  mode    /beacon  frequency

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "comms/web.h"
#include "drivetrain/diff_drive.h"
#include "behaviors/autonomous.h"
#include "sensors/beacon.h"

/// WiFi network name the robot creates.
static const char* SSID = "Rocinante";
/// WiFi password (8+ characters).
static const char* PASS = "changeme123";

/// Forward/back wheel speed (counts/s) when ▲/▼ (W/S) is held. Set at lab.
static const float MAX_SPEED = 0;
/// Turn rate (counts/s) when ◀/▶ (A/D) is held. Set at lab.
static const float MAX_TURN  = 0;
/// No command for this long (ms) = connection lost -> stop.
static const unsigned long TIMEOUT_MS = 1000;

/// Web server listening on port 80 (normal http).
static WebServer server(80);
/// millis() of the last drive command (for the safety stop).
static unsigned long lastCmdTime = 0;

/// The control page (HTML + JavaScript) sent to the phone. No need to edit.
static const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Rocinante</title>
<style>
  body{font-family:sans-serif;max-width:420px;margin:0 auto;padding:16px;background:#111;color:#eee;
       -webkit-user-select:none;user-select:none}
  h2{margin:0 0 4px}
  #status{font-size:14px;color:#aaa}
  .hint{font-size:13px;color:#888;margin:12px 0 8px}
  .pad{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:8px 0 20px}
  .pad button{height:84px;font-size:32px;background:#333;color:#eee;border:0;border-radius:12px;
              touch-action:none;-webkit-touch-callout:none}
  .pad button.on{background:#2e7d32}
  .half{display:flex;gap:8px}
  .half button,#readBeacon{flex:1;font-size:18px;padding:14px;border:0;border-radius:8px;background:#444;color:#eee}
  #readBeacon{width:100%;margin-top:8px}
  .row{margin:18px 0}
  #beacon{font-size:22px}
</style></head><body>
<h2>Rocinante</h2>
<div id="status">connecting...</div>
<div class="hint">Hold a button (or W A S D) to drive. Release = stop.</div>

<div class="pad">
  <span></span><button id="up">&#9650;</button><span></span>
  <button id="left">&#9664;</button><span></span><button id="right">&#9654;</button>
  <span></span><button id="down">&#9660;</button><span></span>
</div>

<div class="half"><button id="auto">Auto</button><button id="manual">Manual</button></div>

<div class="row">Beacon: <span id="beacon">--</span> Hz
  <button id="readBeacon">Read beacon</button></div>

<script>
const $ = id => document.getElementById(id);
// which directions are held right now (from buttons or keys)
const held = {up:false, down:false, left:false, right:false};
let v = 0, w = 0, lastSent = '', lastSendTime = 0;

function showBeacon(t){ $('beacon').textContent = (t.trim() === '0') ? 'none' : t.trim(); }

function send(force){
  const q = '/cmd?v=' + v + '&w=' + w;
  if (q === lastSent && !force) return;
  lastSent = q; lastSendTime = Date.now();
  fetch(q).then(r => r.text()).then(t => { showBeacon(t); $('status').textContent = 'connected'; })
          .catch(() => { $('status').textContent = 'NO CONNECTION'; });
}

// held directions -> speed % and turn % (combos work: up+left = curve left)
function update(){
  v = (held.up ? 100 : 0) - (held.down ? 100 : 0);
  w = (held.left ? 100 : 0) - (held.right ? 100 : 0);
  for (const d in held) $(d).classList.toggle('on', held[d]);
  send(false);
}
function press(d, isDown){ if (held[d] !== isDown) { held[d] = isDown; update(); } }

// at most 10 sends/s, only on change; keep-alive every 300 ms while moving
setInterval(() => {
  if ((v !== 0 || w !== 0) && Date.now() - lastSendTime > 300) send(true);
  else send(false);
}, 100);

// on-screen buttons: hold to drive, release to stop
for (const d in held) {
  const b = $(d);
  b.addEventListener('pointerdown', e => { b.setPointerCapture(e.pointerId); press(d, true); });
  for (const ev of ['pointerup', 'pointercancel', 'lostpointercapture'])
    b.addEventListener(ev, () => press(d, false));
  b.addEventListener('contextmenu', e => e.preventDefault());
}

// keyboard: W A S D
const keys = {w:'up', s:'down', a:'left', d:'right'};
document.addEventListener('keydown', e => { const d = keys[e.key.toLowerCase()]; if (d) { e.preventDefault(); press(d, true); } });
document.addEventListener('keyup',   e => { const d = keys[e.key.toLowerCase()]; if (d) press(d, false); });
// switched tabs/apps while holding a key? release everything
window.addEventListener('blur', () => { for (const d in held) held[d] = false; update(); });

$('auto').onclick   = () => fetch('/auto');
$('manual').onclick = () => fetch('/manual');
$('readBeacon').onclick = () => fetch('/beacon').then(r => r.text()).then(showBeacon);

send(true);
</script></body></html>
)rawliteral";

// ---------------------------------------------------------------------------
// Request handlers
// ---------------------------------------------------------------------------

/// "/" -> send the control page.
static void handleRoot() {
  server.send(200, "text/html", PAGE);
}

/// "/cmd?v=..&w=.." -> drive (v, w in % -100..100); replies with the beacon frequency.
static void handleCmd() {
  // 1. read the two numbers out of the URL (they arrive as text, so convert to float)
  float v = server.arg("v").toFloat();   // speed %: +100 forward, -100 back, 0 stop
  float w = server.arg("w").toFloat();   // turn %: +100 left, -100 right, 0 straight

  // 2. convert percent -> counts/s
  float speed = v * MAX_SPEED / 100.0;
  float turn  = w * MAX_TURN / 100.0;

  // 3. drive!
  diffDriveSet(speed, turn);

  // 4. remember WHEN this command came in (for the safety stop in step 6)
  lastCmdTime = millis();

  // 5. reply with the beacon frequency (the page shows it)
  server.send(200, "text/plain", String(beaconFrequency()));
}

/// "/auto" -> start autonomous mode.
static void handleAuto() {
  autonomousStart();
  server.send(200, "text/plain", "ok");
}

/// "/manual" -> stop autonomous mode.
static void handleManual() {
  autonomousStop();
  server.send(200, "text/plain", "ok");
}

/// "/beacon" -> reply with the beacon frequency.
static void handleBeacon() {
  server.send(200, "text/plain", String(beaconFrequency()));
}

void webSetup() {
  // 1. create the "Rocinante" WiFi network
  WiFi.softAP(SSID, PASS);

  // 2. connect each URL path to its handler function
  server.on("/",       handleRoot);
  server.on("/cmd",    handleCmd);
  server.on("/auto",   handleAuto);
  server.on("/manual", handleManual);
  server.on("/beacon", handleBeacon);

  // 3. start listening for requests
  server.begin();

  // 4. print the address so you know what to type on your phone
  Serial.print("Connect to WiFi '");
  Serial.print(SSID);
  Serial.print("', then open http://");
  Serial.println(WiFi.softAPIP());
}

void webUpdate() {
  server.handleClient();   // answer any waiting requests

  // safety: no command for too long? stop.
  if (millis() - lastCmdTime >= TIMEOUT_MS) {
    diffDriveStop();
  }
}
