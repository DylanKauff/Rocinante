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
  #gx,#gy{width:30%;font-size:18px;padding:10px;border:0;border-radius:8px;background:#333;color:#eee}
  .half button,#readBeacon,#servo,#auto,#claw{flex:1;font-size:18px;padding:14px;border:0;border-radius:8px;background:#444;color:#eee}
  #readBeacon,#servo,#auto{width:100%;margin-top:8px}
  #servo.on,#auto.on,#claw.on,.arm.on{background:#2e7d32}
  #team.red{background:#c62828;color:#fff} #team.blue{background:#1565c0;color:#fff}
  #map{width:100%;background:#222;border-radius:8px;margin-top:6px}
  #zone{font-size:20px}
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
<!-- go to a Vive coordinate: type x y (same numbers as Position), Go. Any drive button / STOP ends it -->
<div class="row">Go to (Vive x, y):
  <div class="half"><input id="gx" type="number" placeholder="x"><input id="gy" type="number" placeholder="y">
    <button id="go">Go</button><button id="goStop">Stop</button></div>
  <span id="goState">--</span></div>
<!-- score (our team's color): low = lines up, drives straight in. high = wall-follows up our ramp, drops over the platform edge -->
<!-- team: tap to switch red <-> blue. Remembered by this phone/laptop (survives a page reload) -->
<div class="row"><button id="team">Team: RED</button></div>
<div class="row half"><button id="scoreLow">Score low goal</button><button id="scoreHigh">Score high goal</button>
  <button id="scoreStop">Stop</button></div>
<div class="row"><span id="scoreState">--</span></div>
<div class="row">Walls (mm): <span id="walls">--</span></div>

<div class="row">Health: <span id="health">--</span></div>
<div class="row">Position: <span id="pos">--</span></div>

<div class="row">Beacon: <span id="beacon">--</span> Hz
  <button id="readBeacon">Refresh</button></div>

<div class="row"><button id="servo">Servo sweep: --</button></div>
<div class="row half"><button id="claw">Close claw</button></div>
<div class="row half"><button class="arm on" id="armUp">Arm up</button><button class="arm" id="armScore">Arm score</button><button class="arm" id="armDown">Arm down</button></div>

<!-- field map + robot: the robot is drawn where it was at the last Refresh (no automatic polling = no stamina) -->
<div class="row">Map: <span id="zone">--</span>
  <canvas id="map" width="400" height="200"></canvas>
  <div class="hint" id="poseText">tap Refresh to show the robot</div></div>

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
  const [st, ps] = t.trim().split('|');   // /status also carries the pose after '|' (for the map)
  if (ps) showPose(ps);
  const [b, h, x, y, s, a, l, f, r] = st.split(',');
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

// health / position / beacon / map: shown from every command reply, or tap Refresh (no automatic polling)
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
const typing = e => e.target.tagName === 'INPUT' && e.target.type === 'number';   // typing in the Go-to boxes
document.addEventListener('keydown', e => { if (typing(e)) return; const d = keys[e.key.toLowerCase()]; if (d) { e.preventDefault(); press(d, true); } });
document.addEventListener('keyup',   e => { if (typing(e)) return; const d = keys[e.key.toLowerCase()]; if (d) press(d, false); });
window.addEventListener('blur', () => { if (mode === 'buttons') stopAll(); });

// ---- mode 2: sliders + STOP ----
$('v').oninput = e => { v = +e.target.value; $('vLabel').textContent = v + '%'; };
$('w').oninput = e => { w = +e.target.value; $('wLabel').textContent = w + '%'; };
$('w').onchange = () => { w = 0; $('w').value = 0; $('wLabel').textContent = '0%'; };
$('stop').onclick = stopAll;

$('auto').onclick  = () => fetch('/auto?on=' + (autoOn ? 0 : 1)).then(r => r.text()).then(t => showAuto(t.trim() === '1'));
$('servo').onclick = () => fetch('/servo?on=' + (servoOn ? 0 : 1)).then(r => r.text()).then(t => showServo(t.trim() === '1'));
// claw: tap = close (grab) / open; button turns green while clamped
let clawClosed = false;
function showClaw(c){ clawClosed = c; $('claw').textContent = c ? 'Open claw (holding)' : 'Close claw'; $('claw').classList.toggle('on', c); }
$('claw').onclick = () => fetch('/claw?closed=' + (clawClosed ? 0 : 1)).then(r => r.text()).then(t => showClaw(t.trim() === '1'));
// arm: 3 buttons (up / score / down); the one the arm is going to turns green. Starts up at power-up.
function showArm(where){
  $('armUp').classList.toggle('on', where === 'up');
  $('armScore').classList.toggle('on', where === 'score');
  $('armDown').classList.toggle('on', where === 'down');
}
function moveArm(where){ fetch('/arm?pos=' + where).then(r => r.text()).then(t => showArm(t.trim())); }
$('armUp').onclick = () => moveArm('up');
$('armScore').onclick = () => moveArm('score');
$('armDown').onclick = () => moveArm('down');
$('readBeacon').onclick = refresh;
// go to: send the typed Vive coordinate; Stop (or any drive command) ends it
$('go').onclick = () => {
  const x = $('gx').value, y = $('gy').value;
  if (x === '' || y === '') { $('goState').textContent = 'type x and y first'; return; }
  showAuto(false);
  fetch('/goto?x=' + x + '&y=' + y).then(r => r.text()).then(t => $('goState').textContent = t);
};
// team: which color's goals Score goes to. Kept in the browser's localStorage so a reload doesn't reset it.
let team = localStorage.getItem('team') || 'red';
function showTeam(){ $('team').textContent = 'Team: ' + team.toUpperCase(); $('team').className = team; }
$('team').onclick = () => { team = team === 'red' ? 'blue' : 'red'; localStorage.setItem('team', team); showTeam(); };
showTeam();
function scoreGoal(g){ showAuto(false); fetch('/score' + (g ? '?goal=' + g + '&team=' + team : '')).then(r => r.text()).then(t => $('scoreState').textContent = t); }
$('scoreLow').onclick = () => scoreGoal('low');
$('scoreHigh').onclick = () => scoreGoal('high');
$('scoreStop').onclick = () => scoreGoal('');
$('goStop').onclick = () => fetch('/goto').then(r => r.text()).then(t => $('goState').textContent = t);   // health + position + beacon + servo + auto + walls, once

// ---- field map: shapes from /map (once), robot from the Refresh reply ----
let field = null, pose = null, view = null;

function loadMap(){
  fetch('/map').then(r => r.json()).then(m => {
    field = m;
    // fit the field in the canvas, same scale in x and y. Turned 180 deg: Vive +x points LEFT, +y points DOWN
    const pts = m.floor.concat(m.platform), c = $('map'), pad = 10;
    const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]);
    const minX = Math.min(...xs), maxX = Math.max(...xs), minY = Math.min(...ys), maxY = Math.max(...ys);
    const s = (c.width - 2 * pad) / (maxX - minX);
    c.height = (maxY - minY) * s + 2 * pad;
    view = {X: x => c.width - pad - (x - minX) * s, Y: y => pad + (y - minY) * s};
    drawMap();
  }).catch(() => { $('zone').textContent = 'map not loaded'; });
}

function drawMap(){
  if (!field) return;
  const g = $('map').getContext('2d'), {X, Y} = view;
  g.clearRect(0, 0, $('map').width, $('map').height);
  const shape = (pts, fill) => {
    g.beginPath();
    pts.forEach((p, i) => i ? g.lineTo(X(p[0]), Y(p[1])) : g.moveTo(X(p[0]), Y(p[1])));
    g.closePath(); g.fillStyle = fill; g.fill(); g.strokeStyle = '#777'; g.stroke();
  };
  shape(field.floor, '#3a3a3a');                      // floor: dark grey
  field.ramps.forEach(r => shape(r, '#8d6e3f'));      // ramps: brown
  shape(field.platform, '#c9a36a');                   // platform: tan
  field.dead.forEach(d => shape(d, '#5c1f1f'));       // dead zones: dark red
  field.goals.forEach(([name, x1, y1, x2, y2]) => {   // goals: thick red/blue line + label
    g.strokeStyle = name.startsWith('red') ? '#ff5252' : '#448aff'; g.lineWidth = 5;
    g.beginPath(); g.moveTo(X(x1), Y(y1)); g.lineTo(X(x2), Y(y2)); g.stroke(); g.lineWidth = 1;
    g.fillStyle = '#fff'; g.font = '10px sans-serif';
    g.fillText(name.split(' ')[1], (X(x1) + X(x2)) / 2 + 4, (Y(y1) + Y(y2)) / 2 - 4);
  });
  if (!pose) return;
  g.fillStyle = '#ffeb3b';                            // raw Vive readings: yellow dots
  [[pose.lx, pose.ly], [pose.rx, pose.ry]].forEach(([x, y]) => {
    if (x && y) { g.beginPath(); g.arc(X(x), Y(y), 3, 0, 7); g.fill(); }
  });
  if (!pose.valid) return;
  const a = pose.deg * Math.PI / 180 + Math.PI, px = X(pose.x), py = Y(pose.y), L = 14;   // robot: arrow pointing forward
  g.beginPath();
  g.moveTo(px + L * Math.cos(a), py - L * Math.sin(a));
  g.lineTo(px + 0.6 * L * Math.cos(a + 2.5), py - 0.6 * L * Math.sin(a + 2.5));
  g.lineTo(px + 0.6 * L * Math.cos(a - 2.5), py - 0.6 * L * Math.sin(a - 2.5));
  g.closePath(); g.fillStyle = pose.slip ? '#ff5252' : '#69f0ae'; g.fill();   // red = slipping
}

// pose part of the /status reply: "valid,x,y,deg,leftX,leftY,rightX,rightY,zone,slipping,spacing,errMm"
function showPose(t){
  const v = t.trim().split(',');
  pose = {valid: v[0] === '1', x: +v[1], y: +v[2], deg: +v[3], lx: +v[4], ly: +v[5], rx: +v[6], ry: +v[7],
          zone: v[8], slip: v[9] === '1', spacing: v[10], err: v[11]};
  $('zone').textContent = !pose.valid ? 'waiting for both Vives' : pose.zone + (pose.slip ? '  SLIPPING' : '');
  $('poseText').textContent = 'x ' + pose.x + '  y ' + pose.y + '  heading ' + pose.deg + '°  ±' + pose.err +
                              ' mm   |  Vive spacing ' + pose.spacing;
  drawMap();
}

let saved = 'buttons';
try { saved = localStorage.getItem('mode') || 'buttons'; } catch (e) {}
setMode(saved);
loadMap();
</script></body></html>
)rawliteral";
