// Web control: ESP32 makes its own WiFi (AP mode) and serves a page; URLs below drive the robot.
//   /  page    /cmd?v=..&w=..  drive (% speed, % turn)    /beacon  frequency
//   /servo?on=1|0  IR sweep on/off    /status  "beacon,health,x,y,servo" for the page readout
//   (autonomous /auto /manual commented out for now)

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "comms/web.h"
#include "drivetrain/diff_drive.h"
// #include "behaviors/autonomous.h"   // autonomous off for now
#include "behaviors/ir_sweep.h"
#include "sensors/beacon.h"
#include "comms/tophat.h"
#include "sensors/vive.h"

/// WiFi network name the robot creates.
static const char* SSID = "Rocinante";
/// WiFi password (8+ characters).
static const char* PASS = "changeme123";

/// Wheel speed (counts/s) for ▲/▼ (W/S) held, or speed slider at 100%. Set at lab.
static const float MAX_SPEED = 0;
/// Turn rate (counts/s) for ◀/▶ (A/D) held, or turn slider at 100%. Set at lab.
static const float MAX_TURN  = 0;
/// No command for this long (ms) = connection lost -> stop.
static const unsigned long TIMEOUT_MS = 1000;

/// Web server listening on port 80 (normal http).
static WebServer server(80);
/// millis() of the last drive command (for the safety stop).
static unsigned long lastCmdTime = 0;

/// Robot status as text for the page: "beacon,health,x,y,servo" (x = y = 0 -> no Vive fix; servo 1 = sweeping).
static String statusText() {
  return String(beaconFrequency()) + "," + String(tophatHealth()) + "," + String(viveX()) + "," + String(viveY()) + "," + String(irSweepEnabled() ? 1 : 0);
}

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
  .tabs{display:flex;gap:8px;margin:12px 0}
  .tabs button{flex:1;font-size:16px;padding:10px;border:0;border-radius:8px;background:#333;color:#aaa}
  .tabs button.on{background:#1565c0;color:#fff}
  .hint{font-size:13px;color:#888;margin:4px 0 8px}
  .pad{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:8px 0 20px}
  .pad button{height:84px;font-size:32px;background:#333;color:#eee;border:0;border-radius:12px;
              touch-action:none;-webkit-touch-callout:none}
  .pad button.on{background:#2e7d32}
  .row{margin:18px 0}
  label{display:flex;justify-content:space-between;font-size:18px}
  input[type=range]{width:100%;height:40px}
  #stop{width:100%;font-size:24px;padding:14px;border:0;border-radius:8px;margin:4px 0 20px;background:#c62828;color:#fff}
  .half{display:flex;gap:8px}
  .half button,#readBeacon,#servo{flex:1;font-size:18px;padding:14px;border:0;border-radius:8px;background:#444;color:#eee}
  #readBeacon,#servo{width:100%;margin-top:8px}
  #servo.on{background:#2e7d32}
  #beacon,#health,#pos{font-size:22px}
  .dead{color:#ef5350}
</style></head><body>
<h2>Rocinante</h2>
<div id="status">connecting...</div>

<div class="tabs"><button id="tabButtons">Buttons / WASD</button><button id="tabSliders">Sliders</button></div>

<!-- mode 1: hold-to-drive arrow pad + W A S D -->
<div id="modeButtons">
  <div class="hint">Hold a button (or W A S D) to drive. Release = stop.</div>
  <div class="pad">
    <span></span><button id="up">&#9650;</button><span></span>
    <button id="left">&#9664;</button><span></span><button id="right">&#9654;</button>
    <span></span><button id="down">&#9660;</button><span></span>
  </div>
</div>

<!-- mode 2: speed + turn sliders + STOP -->
<div id="modeSliders">
  <div class="row"><label>Speed <span id="vLabel">0%</span></label>
    <input type="range" id="v" min="-100" max="100" value="0"></div>
  <div class="row"><label>Turn (snaps back) <span id="wLabel">0%</span></label>
    <input type="range" id="w" min="-100" max="100" value="0"></div>
  <button id="stop">STOP</button>
</div>

<!-- autonomous off for now
<div class="half"><button id="auto">Auto</button><button id="manual">Manual</button></div>
-->

<div class="row">Health: <span id="health">--</span></div>
<div class="row">Position: <span id="pos">--</span></div>

<div class="row">Beacon: <span id="beacon">--</span> Hz
  <button id="readBeacon">Refresh</button></div>

<div class="row"><button id="servo">IR sweep: --</button></div>

<script>
const $ = id => document.getElementById(id);
const held = {up:false, down:false, left:false, right:false};   // arrow pad state
let mode = 'buttons';                                            // 'buttons' or 'sliders'
let v = 0, w = 0, lastSent = '', lastSendTime = 0;

function showBeacon(t){ $('beacon').textContent = (t.trim() === '0') ? 'none' : t.trim(); }

// show the sweep switch state (tap = flip it)
let servoOn = true;
function showServo(on){ servoOn = on; $('servo').textContent = 'IR sweep: ' + (on ? 'ON' : 'OFF'); $('servo').classList.toggle('on', on); }

// reply from /cmd or /status: "beacon,health,x,y,servo"
function showStatus(t){
  const [b, h, x, y, s] = t.trim().split(',');
  if (s !== undefined) showServo(s === '1');
  showBeacon(b);
  $('health').textContent = (h === '0') ? '0  DEAD' : h;
  $('health').classList.toggle('dead', h === '0');
  $('pos').textContent = (x === '0' && y === '0') ? 'no Vive signal' : '(' + x + ', ' + y + ')';
  $('status').textContent = 'connected';
}

function send(force){
  const q = '/cmd?v=' + v + '&w=' + w;
  if (q === lastSent && !force) return;
  lastSent = q; lastSendTime = Date.now();
  fetch(q).then(r => r.text()).then(showStatus)
          .catch(() => { $('status').textContent = 'NO CONNECTION'; });
}

// talk to the robot ONLY when something changes on the page.
// exception: while moving, repeat the command every 500 ms so the robot's 1 s safety stop doesn't trigger.
setInterval(() => {
  if ((v !== 0 || w !== 0) && Date.now() - lastSendTime > 500) send(true);
  else send(false);
}, 100);

// health / position / beacon: shown from every command reply, or tap Refresh (no automatic polling)
function refresh(){
  fetch('/status').then(r => r.text()).then(showStatus)
    .catch(() => { $('status').textContent = 'NO CONNECTION'; });
}

// stop everything and reset both control sets
function stopAll(){
  for (const d in held) { held[d] = false; $(d).classList.remove('on'); }
  $('v').value = 0; $('w').value = 0; $('vLabel').textContent = '0%'; $('wLabel').textContent = '0%';
  v = 0; w = 0; send(true);
}

// switch between the two control modes (robot stops when you switch)
function setMode(m){
  mode = m;
  $('modeButtons').style.display = (m === 'buttons') ? '' : 'none';
  $('modeSliders').style.display = (m === 'sliders') ? '' : 'none';
  $('tabButtons').classList.toggle('on', m === 'buttons');
  $('tabSliders').classList.toggle('on', m === 'sliders');
  try { localStorage.setItem('mode', m); } catch (e) {}
  stopAll();
}
$('tabButtons').onclick = () => setMode('buttons');
$('tabSliders').onclick = () => setMode('sliders');

// ---- mode 1: arrow pad + W A S D ----
function updateFromPad(){
  v = (held.up ? 100 : 0) - (held.down ? 100 : 0);
  w = (held.left ? 100 : 0) - (held.right ? 100 : 0);
  for (const d in held) $(d).classList.toggle('on', held[d]);
  send(false);
}
function press(d, isDown){
  if (mode !== 'buttons') return;
  if (held[d] !== isDown) { held[d] = isDown; updateFromPad(); }
}
for (const d in held) {
  const b = $(d);
  b.addEventListener('pointerdown', e => { b.setPointerCapture(e.pointerId); press(d, true); });
  for (const ev of ['pointerup', 'pointercancel', 'lostpointercapture'])
    b.addEventListener(ev, () => press(d, false));
  b.addEventListener('contextmenu', e => e.preventDefault());
}
const keys = {w:'up', s:'down', a:'left', d:'right'};
document.addEventListener('keydown', e => { const d = keys[e.key.toLowerCase()]; if (d) { e.preventDefault(); press(d, true); } });
document.addEventListener('keyup',   e => { const d = keys[e.key.toLowerCase()]; if (d) press(d, false); });
window.addEventListener('blur', () => { if (mode === 'buttons') stopAll(); });

// ---- mode 2: sliders + STOP ----
$('v').oninput = e => { v = +e.target.value; $('vLabel').textContent = v + '%'; };
$('w').oninput = e => { w = +e.target.value; $('wLabel').textContent = w + '%'; };
$('w').onchange = () => { w = 0; $('w').value = 0; $('wLabel').textContent = '0%'; };
$('stop').onclick = stopAll;

// autonomous off for now
// $('auto').onclick   = () => fetch('/auto');
// $('manual').onclick = () => fetch('/manual');
$('servo').onclick = () => fetch('/servo?on=' + (servoOn ? 0 : 1)).then(r => r.text()).then(t => showServo(t.trim() === '1'));
$('readBeacon').onclick = refresh;   // health + position + beacon + servo, once

let saved = 'buttons';
try { saved = localStorage.getItem('mode') || 'buttons'; } catch (e) {}
setMode(saved);
</script></body></html>
)rawliteral";

// ---------------------------------------------------------------------------
// Request handlers
// ---------------------------------------------------------------------------

/// "/" -> send the control page.
static void handleRoot() {
  tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
  server.send(200, "text/html", PAGE);
}

/// "/cmd?v=..&w=.." -> drive (v, w in % -100..100); replies with statusText().
static void handleCmd() {
  tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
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

  // 5. reply with beacon, health, and position (the page shows them)
  server.send(200, "text/plain", statusText());
}

// autonomous off for now
// /// "/auto" -> start autonomous mode.
// static void handleAuto() {
//   tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
//   autonomousStart();
//   server.send(200, "text/plain", "ok");
// }
//
// /// "/manual" -> stop autonomous mode.
// static void handleManual() {
//   tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
//   autonomousStop();
//   server.send(200, "text/plain", "ok");
// }

/// "/servo?on=1|0" -> IR sweep on/off; replies 1 or 0 (the new state).
static void handleServo() {
  tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
  irSweepSetEnabled(server.arg("on") == "1");
  server.send(200, "text/plain", irSweepEnabled() ? "1" : "0");
}

/// "/beacon" -> reply with the beacon frequency.
static void handleBeacon() {
  tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
  server.send(200, "text/plain", String(beaconFrequency()));
}

/// "/status" -> reply with statusText() (the page asks once a second when idle).
static void handleStatus() {
  tophatCountPacket();   // every request = 1 WiFi packet for the Top Hat
  server.send(200, "text/plain", statusText());
}

void webSetup() {
  // 1. create the "Rocinante" WiFi network
  WiFi.softAP(SSID, PASS);

  // 2. connect each URL path to its handler function
  server.on("/",       handleRoot);
  server.on("/cmd",    handleCmd);
  // server.on("/auto",   handleAuto);     // autonomous off for now
  // server.on("/manual", handleManual);
  server.on("/servo",  handleServo);
  server.on("/beacon", handleBeacon);
  server.on("/status", handleStatus);

  // 3. start listening for requests
  server.begin();

  // 4. print the address so you know what to type on your phone
  Serial.print("Connect to WiFi '");
  Serial.print(SSID);
  Serial.print("', then open http://");
  Serial.println(WiFi.softAPIP());
}

void webUpdate() {
  // answer waiting requests, but only every 10 ms: checking the network every loop
  // keeps the WiFi stack busy and delays other interrupts (the Vive needs them on time)
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck >= 10) {
    lastCheck = millis();
    server.handleClient();
  }

  // safety: no command for too long? stop.
  if (millis() - lastCmdTime >= TIMEOUT_MS) {
    diffDriveStop();
  }
}
