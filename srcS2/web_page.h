// The phone control page (HTML + JavaScript) that WebControl serves at "/". Only web.cpp includes it.
#pragma once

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
  .half button,#readBeacon,#servo,#auto{flex:1;font-size:18px;padding:14px;border:0;border-radius:8px;background:#444;color:#eee}
  #readBeacon,#servo,#auto{width:100%;margin-top:8px}
  #servo.on,#auto.on{background:#2e7d32}
  #beacon,#health,#pos,#walls{font-size:22px}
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

<div class="row"><button id="auto">Autonomous: --</button></div>
<div class="row">Walls (mm): <span id="walls">--</span></div>

<div class="row">Health: <span id="health">--</span></div>
<div class="row">Position: <span id="pos">--</span></div>

<div class="row">Beacon: <span id="beacon">--</span> Hz
  <button id="readBeacon">Refresh</button></div>

<div class="row"><button id="servo">Servo sweep: --</button></div>

<script>
const $ = id => document.getElementById(id);
const held = {up:false, down:false, left:false, right:false};   // arrow pad state
let mode = 'buttons';                                            // 'buttons' or 'sliders'
let v = 0, w = 0, lastSent = '', lastSendTime = 0;

function showBeacon(t){ $('beacon').textContent = (t.trim() === '0') ? 'none' : t.trim(); }

// show the sweep switch state (tap = flip it)
let servoOn = false;
function showServo(on){ servoOn = on; $('servo').textContent = 'Servo sweep: ' + (on ? 'ON' : 'OFF'); $('servo').classList.toggle('on', on); }

// show the autonomous switch state (tap = flip it; any drive command also turns it off)
let autoOn = false;
function showAuto(on){ autoOn = on; $('auto').textContent = 'Autonomous: ' + (on ? 'ON' : 'OFF'); $('auto').classList.toggle('on', on); }

// reply from /cmd or /status: "beacon,health,x,y,servo,auto,left,front,right"
function showStatus(t){
  const [b, h, x, y, s, a, l, f, r] = t.trim().split(',');
  if (s !== undefined) showServo(s === '1');
  if (a !== undefined) showAuto(a === '1');
  if (r !== undefined) $('walls').textContent = 'L ' + l + '   F ' + f + '   R ' + r + '   (0 = nothing)';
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

// talk to the robot ONLY when something changes (1 packet = 1 stamina):
// press = 1 packet, hold = nothing more, release = 1 packet (stop). Sliders: at most 10 sends/s while dragging.
setInterval(() => send(false), 100);

// safety: the robot keeps doing the last command, so stop it if you leave the page or lock the phone
document.addEventListener('visibilitychange', () => { if (document.hidden) stopAll(); });
window.addEventListener('pagehide', stopAll);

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

$('auto').onclick  = () => fetch('/auto?on=' + (autoOn ? 0 : 1)).then(r => r.text()).then(t => showAuto(t.trim() === '1'));
$('servo').onclick = () => fetch('/servo?on=' + (servoOn ? 0 : 1)).then(r => r.text()).then(t => showServo(t.trim() === '1'));
$('readBeacon').onclick = refresh;   // health + position + beacon + servo + auto + walls, once

let saved = 'buttons';
try { saved = localStorage.getItem('mode') || 'buttons'; } catch (e) {}
setMode(saved);
</script></body></html>
)rawliteral";
