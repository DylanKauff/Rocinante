// WiFi + webpage to drive the robot (4.2.3) and show the beacon (4.2.4).
// The ESP32 makes its own WiFi network (AP mode) and runs a small web server.
// The page (PAGE below) calls these URLs:
//   /                  -> sends the page
//   /cmd?v=..&w=..     -> v = speed %, w = turn % (-100..100); replies with beacon freq
//   /auto  /manual     -> start / stop autonomous mode
//   /beacon            -> replies with beacon freq
// The page only sends when something changes (max 10/s), plus a keep-alive every
// 300 ms while moving. Final project: every packet received costs 1 stamina.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "web.h"
#include "motion/drive.h"
#include "auto.h"
#include "beacon.h"

static const char* SSID = "Rocinante";
static const char* PASS = "changeme123";   // 8+ characters

static const float MAX_SPEED = 0;    // counts/s at 100% speed slider — set at lab
static const float MAX_TURN  = 0;    // counts/s at 100% turn slider — set at lab
static const unsigned long TIMEOUT_MS = 1000;   // no command this long -> stop

static WebServer server(80);
static unsigned long lastCmdTime = 0;

// ---------------------------------------------------------------------------
// Webpage (HTML + JavaScript). You don't need to edit this.
// ---------------------------------------------------------------------------
static const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Rocinante</title>
<style>
  body{font-family:sans-serif;max-width:420px;margin:0 auto;padding:16px;background:#111;color:#eee}
  h2{margin:0 0 12px}
  .row{margin:18px 0}
  label{display:flex;justify-content:space-between;font-size:18px}
  input[type=range]{width:100%;height:40px}
  button{font-size:18px;padding:14px;border:0;border-radius:8px;margin:4px 0;width:100%}
  #stop{background:#c62828;color:#fff;font-size:24px}
  .half{display:flex;gap:8px}.half button{background:#444;color:#eee}
  #status{font-size:14px;color:#aaa}
  #beacon{font-size:22px}
</style></head><body>
<h2>Rocinante</h2>
<div id="status">connecting...</div>

<div class="row"><label>Speed <span id="vLabel">0%</span></label>
  <input type="range" id="v" min="-100" max="100" value="0"></div>
<div class="row"><label>Turn (snaps back) <span id="wLabel">0%</span></label>
  <input type="range" id="w" min="-100" max="100" value="0"></div>

<button id="stop">STOP</button>
<div class="half"><button id="auto">Auto</button><button id="manual">Manual</button></div>

<div class="row">Beacon: <span id="beacon">--</span> Hz
  <button id="readBeacon" style="background:#444;color:#eee">Read beacon</button></div>

<script>
const $ = id => document.getElementById(id);
let v = 0, w = 0, lastSent = '', lastSendTime = 0;

function showBeacon(t){ $('beacon').textContent = (t.trim() === '0') ? 'none' : t.trim(); }

function send(force){
  const q = '/cmd?v=' + v + '&w=' + w;
  if (q === lastSent && !force) return;
  lastSent = q; lastSendTime = Date.now();
  fetch(q).then(r => r.text()).then(t => { showBeacon(t); $('status').textContent = 'connected'; })
          .catch(() => { $('status').textContent = 'NO CONNECTION'; });
}

// at most 10 sends/s, only on change; keep-alive every 300 ms while moving
setInterval(() => {
  if ((v !== 0 || w !== 0) && Date.now() - lastSendTime > 300) send(true);
  else send(false);
}, 100);

$('v').oninput = e => { v = +e.target.value; $('vLabel').textContent = v + '%'; };
$('w').oninput = e => { w = +e.target.value; $('wLabel').textContent = w + '%'; };
$('w').onchange = () => { w = 0; $('w').value = 0; $('wLabel').textContent = '0%'; };

$('stop').onclick = () => {
  v = 0; w = 0; $('v').value = 0; $('w').value = 0;
  $('vLabel').textContent = '0%'; $('wLabel').textContent = '0%';
  send(true);
};
$('auto').onclick   = () => fetch('/auto');
$('manual').onclick = () => fetch('/manual');
$('readBeacon').onclick = () => fetch('/beacon').then(r => r.text()).then(showBeacon);

send(true);
</script></body></html>
)rawliteral";

// ---------------------------------------------------------------------------
// Request handlers: one function per URL. YOUR PART (see lesson).
// ---------------------------------------------------------------------------

static void handleRoot() {
  // TODO: send PAGE as "text/html"
}

static void handleCmd() {
  // TODO: read "v" and "w", convert % -> counts/s, call driveSet(),
  //       remember the time, reply with the beacon frequency as "text/plain"
}

static void handleAuto() {
  // TODO: start autonomous mode, reply "ok"
}

static void handleManual() {
  // TODO: stop autonomous mode, reply "ok"
}

static void handleBeacon() {
  // TODO: reply with the beacon frequency as "text/plain"
}

void webSetup() {
  // TODO: start the WiFi network, connect each URL to its handler, start the server,
  //       print the IP address to Serial
}

void webUpdate() {
  server.handleClient();
  // TODO: safety — if no /cmd for TIMEOUT_MS, stop the robot
}
