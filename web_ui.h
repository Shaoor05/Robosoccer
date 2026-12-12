#pragma once
#include <pgmspace.h>

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>Soccer Bot Controller</title>
<style>
* { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
body {
  margin: 0; padding: 12px; background: #0d141b; color: #e8f1f8;
  font-family: Arial, sans-serif; text-align: center; touch-action: none; user-select: none;
}
h2 { color: #00e5ff; margin: 8px; }
.panel { max-width: 440px; margin: auto; }
.status { margin: 10px; color: #43d17a; font-size: 14px; }
.srcBadge {
  display: inline-block; padding: 2px 8px; border-radius: 10px;
  background: #1d3144; color: #00e5ff; font-size: 12px; margin-left: 6px;
}
.row { display: flex; justify-content: center; gap: 9px; margin: 9px 0; }
button {
  border: 0; border-radius: 12px; background: #263b50; color: white;
  font-weight: bold; font-size: 21px; touch-action: none;
}
button:active, button.on { background: #00a8cc; }
#joyWrap { display: flex; justify-content: center; margin: 15px 0; }
#joy {
  width: 240px; height: 240px; border-radius: 50%; border: 2px solid #31516b;
  background: #172633; position: relative; touch-action: none;
}
#knob {
  position: absolute; width: 90px; height: 90px; left: 75px; top: 75px;
  border-radius: 50%; background: #00a8cc; border: 3px solid #00e5ff;
}
#pads { display: none; }
.pad { width: 75px; height: 62px; }
#toggle { flex: 1; height: 55px; font-size: 15px; }
#boost { flex: 1; height: 55px; font-size: 16px; }
#boost.on { background: #ff9800; }
#stopBtn { width: 100%; height: 55px; background: #e53935; font-size: 20px; }
.sliderBox { margin: 18px 0; text-align: left; }
.sliderTop { display: flex; justify-content: space-between; color: #b7c9d8; }
input[type=range] { width: 100%; height: 35px; accent-color: #00e5ff; }
.readout { font-size: 13px; color: #9fb4c6; margin-top: 12px; }
</style>
</head>
<body>
<div class="panel">
  <h2>SOCCER BOT</h2>
  <div class="status">
    <span id="dot">&#9679;</span>
    <span id="stText">Connecting...</span>
    <span id="srcBadge" class="srcBadge">IDLE</span>
  </div>
  <div id="joyWrap"><div id="joy"><div id="knob"></div></div></div>
  <div id="pads">
    <div class="row">
      <button class="pad" data-x="-1" data-y="1">&#8598;</button>
      <button class="pad" data-x="0" data-y="1">&#11014;</button>
      <button class="pad" data-x="1" data-y="1">&#8599;</button>
    </div>
    <div class="row">
      <button class="pad" data-x="-1" data-y="0">&#11013;</button>
      <button class="pad" data-x="0" data-y="0">&#9679;</button>
      <button class="pad" data-x="1" data-y="0">&#10145;</button>
    </div>
    <div class="row">
      <button class="pad" data-x="-1" data-y="-1">&#8601;</button>
      <button class="pad" data-x="0" data-y="-1">&#11015;</button>
      <button class="pad" data-x="1" data-y="-1">&#8600;</button>
    </div>
  </div>
  <div class="row">
    <button id="toggle">Switch to D-Pad</button>
    <button id="boost">BOOST (HOLD)</button>
  </div>
  <div class="sliderBox">
    <div class="sliderTop"><span>Motor power</span><span><b id="pct">60</b>%</span></div>
    <input id="power" type="range" min="20" max="100" value="60">
  </div>
  <div class="row"><button id="stopBtn">STOP</button></div>
  <div class="readout">LEFT: <span id="lv">0</span> &nbsp;|&nbsp; RIGHT: <span id="rv">0</span></div>
  <div class="readout">D-pad LEFT / RIGHT = timed 90&deg; turns &bull; RC iBUS auto-overrides Wi-Fi</div>
</div>
<script>
const $ = id => document.getElementById(id);
let x = 0, y = 0, boost = false, power = 60, active = false, busy = false;
let lastSent = "", lastOkTime = 0, turnTimer = null, turnId = 0;
const TURN_90_MS = 450;

function compute() {
  const p = boost ? 1 : power / 100;
  let l = y + x, r = y - x;
  const m = Math.max(1, Math.abs(l), Math.abs(r));
  return [Math.round((l / m) * 255 * p), Math.round((r / m) * 255 * p)];
}

async function push(force) {
  const [l, r] = compute();
  $("lv").textContent = l;
  $("rv").textContent = r;
  const key = l + "," + r;
  if (!force && !active && key === lastSent) return;
  if (busy) return;
  busy = true;
  try {
    const res = await fetch("/drive?l=" + l + "&r=" + r, { cache: "no-store" });
    if (res.ok) {
      lastOkTime = Date.now();
      lastSent = key;
      const src = await res.text();
      $("srcBadge").textContent = src;
    }
  } catch (e) {}
  busy = false;
}

function cancelTurn() {
  turnId++;
  if (turnTimer !== null) { clearTimeout(turnTimer); turnTimer = null; }
}

function startTurn(direction) {
  cancelTurn();
  const thisTurn = turnId;
  x = direction; y = 0; active = true;
  push(true);
  turnTimer = setTimeout(() => {
    if (thisTurn !== turnId) return;
    x = 0; y = 0; active = false; turnTimer = null;
    push(true);
  }, TURN_90_MS);
}

function stopAll() {
  cancelTurn();
  x = 0; y = 0; active = false; boost = false;
  $("boost").classList.remove("on");
  if (typeof moveKnob === "function") moveKnob(0, 0);
  push(true);
}

setInterval(() => {
  push(false);
  const connected = Date.now() - lastOkTime < 1500;
  $("dot").style.color = connected ? "#43d17a" : "#e53935";
  $("stText").textContent = connected ? "Connected" : "Disconnected";
}, 60);

const joy = $("joy"), knob = $("knob"), R = 75;
function moveKnob(dx, dy) {
  knob.style.left = (75 + dx * R) + "px";
  knob.style.top  = (75 - dy * R) + "px";
}
function joyUpdate(e) {
  const b = joy.getBoundingClientRect();
  let dx = (e.clientX - (b.left + b.width / 2)) / R;
  let dy = -(e.clientY - (b.top + b.height / 2)) / R;
  const len = Math.hypot(dx, dy);
  if (len > 1) { dx /= len; dy /= len; }
  if (Math.abs(dx) < 0.08) dx = 0;
  if (Math.abs(dy) < 0.08) dy = 0;
  x = dx; y = dy; active = true;
  moveKnob(dx, dy);
}
joy.addEventListener("pointerdown", e => { cancelTurn(); joy.setPointerCapture(e.pointerId); joyUpdate(e); });
joy.addEventListener("pointermove", e => { if (joy.hasPointerCapture(e.pointerId)) joyUpdate(e); });
function joyEnd() { x = 0; y = 0; active = false; moveKnob(0, 0); push(true); }
joy.addEventListener("pointerup", joyEnd);
joy.addEventListener("pointercancel", joyEnd);

document.querySelectorAll(".pad").forEach(b => {
  const down = e => {
    e.preventDefault(); b.setPointerCapture(e.pointerId);
    const dx = Number(b.dataset.x), dy = Number(b.dataset.y);
    b.classList.add("on");
    if (dx !== 0 && dy === 0) startTurn(dx);
    else { cancelTurn(); x = dx; y = dy; active = (x !== 0 || y !== 0); }
  };
  const up = () => {
    b.classList.remove("on");
    const dx = Number(b.dataset.x), dy = Number(b.dataset.y);
    if (dx !== 0 && dy === 0) return;
    x = 0; y = 0; active = false; push(true);
  };
  b.addEventListener("pointerdown", down);
  b.addEventListener("pointerup", up);
  b.addEventListener("pointercancel", up);
});

$("toggle").onclick = () => {
  const showPads = $("pads").style.display !== "block";
  $("pads").style.display = showPads ? "block" : "none";
  $("joyWrap").style.display = showPads ? "none" : "flex";
  $("toggle").textContent = showPads ? "Switch to Joystick" : "Switch to D-Pad";
  stopAll();
};

const boostBtn = $("boost");
boostBtn.addEventListener("pointerdown", e => {
  e.preventDefault(); boostBtn.setPointerCapture(e.pointerId);
  boost = true; boostBtn.classList.add("on"); push(true);
});
function boostOff() { boost = false; boostBtn.classList.remove("on"); push(true); }
boostBtn.addEventListener("pointerup", boostOff);
boostBtn.addEventListener("pointercancel", boostOff);
boostBtn.addEventListener("lostpointercapture", boostOff);

$("power").oninput = e => { power = Number(e.target.value); $("pct").textContent = power; push(true); };
$("stopBtn").onclick = stopAll;

const keys = new Set();
function keyVec() {
  x = (keys.has("d") || keys.has("arrowright") ? 1 : 0) - (keys.has("a") || keys.has("arrowleft") ? 1 : 0);
  y = (keys.has("w") || keys.has("arrowup") ? 1 : 0) - (keys.has("s") || keys.has("arrowdown") ? 1 : 0);
  active = !!(x || y);
}
addEventListener("keydown", e => {
  const k = e.key.toLowerCase();
  if (k === " ") { stopAll(); keys.clear(); return; }
  if (k === "shift") { boost = true; push(true); return; }
  if ("wasd".includes(k) || k.startsWith("arrow")) { e.preventDefault(); cancelTurn(); keys.add(k); keyVec(); }
});
addEventListener("keyup", e => {
  const k = e.key.toLowerCase();
  if (k === "shift") { boost = false; push(true); return; }
  keys.delete(k); keyVec();
  if (!active) push(true);
});
addEventListener("blur", () => { keys.clear(); stopAll(); });
document.addEventListener("visibilitychange", () => { if (document.hidden) { keys.clear(); stopAll(); } });
</script>
</body>
</html>
)rawliteral";
