
#pragma once

#include <WebServer.h>
#include <Preferences.h>

WebServer panel(80);

const int RGB_PIN = 48;

bool panelRunning = false;
String lightMode = "flow";

uint32_t lightColor = 0x8B5CF6;
int brightness = 25;

unsigned long lastLight = 0;

const char DASHBOARD[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta charset="UTF-8">
<title>ESP32 Control Center</title>

<style>
*{box-sizing:border-box}
body{
  margin:0;
  background:#080d17;
  color:#e8edf7;
  font-family:system-ui,sans-serif;
}
main{max-width:850px;margin:auto;padding:24px}
header{
  display:flex;
  align-items:center;
  justify-content:space-between;
  margin-bottom:28px
}
h1{font-size:24px;letter-spacing:3px;margin:0}
h2{font-size:17px;margin-top:0}
small{color:#8492aa}
#connection{color:#fbbf24;font-size:13px}
#connection.online{color:#4ade80}
.grid{
  display:grid;
  grid-template-columns:repeat(2,1fr);
  gap:12px
}
.card{
  padding:20px;
  background:#121b2b;
  border:1px solid #263650;
  border-radius:16px;
  margin-bottom:14px
}
.value{font-size:23px;font-weight:700;margin-top:8px}
label{display:block;margin:16px 0 8px}
input[type=color]{
  width:100%;
  height:55px;
  border:0;
  background:transparent
}
input[type=range]{width:100%;accent-color:#8b5cf6}
select,button{
  width:100%;
  padding:13px;
  font:inherit;
  border-radius:9px;
  border:1px solid #33445c;
  color:white;
  background:#1b293e
}
button{
  margin-top:18px;
  background:#7955db;
  border:0;
  cursor:pointer
}
button:hover{background:#906eef}
#message{font-size:13px;color:#a5b4fc}
@media(max-width:400px){
  main{padding:15px}
  .value{font-size:19px}
}
</style>
</head>

<body>
<main>

<header>
  <div>
    <h1>ESP32 Control Center v2</h1>
    <small>ESP32-S3 Control Center</small>
  </div>
  <span id="connection" role="status">Connecting</span>
</header>

<div class="grid">

  <div class="card">
    <small>Wi-Fi signal</small>
    <div class="value" id="rssi">--</div>
    <canvas id="signalGraph" width="300" height="80"
            style="width:100%;margin-top:12px"></canvas>
    <small>Last 60 seconds</small>
  </div>

  <div class="card">
    <small>IP address</small>
    <div class="value" id="ip">--</div>
  </div>

  <div class="card">
    <small>Free internal RAM</small>
    <div class="value" id="ram">--</div>
    <canvas id="ramGraph" width="300" height="80"
            style="width:100%;margin-top:12px"></canvas>
    <small>Last 60 seconds</small>
  </div>

  <div class="card">
    <small>Free PSRAM</small>
    <div class="value" id="psram">--</div>
  </div>

</div>

<div class="card">
  <h2>Lighting</h2>

  <label>Color</label>
  <input type="color" id="color" value="#8b5cf6">

  <label>Brightness: <span id="level">25</span>%</label>
  <input type="range" id="brightness"
         min="0" max="100" value="25">

  <label>Animation</label>
  <select id="mode">
    <option value="flow">Rainbow Flow</option>
    <option value="solid">Solid Color</option>
    <option value="breath">Breathing</option>
    <option value="pulse">Soft Pulse</option>
    <option value="off">Off</option>
  </select>

  <button id="apply">Apply lighting</button>
  <p id="message"></p>
</div>

<div class="card">
  <h2>System information</h2>
    <p><a style="color:#a5b4fc" href="/ota-admin/">
    Open OTA Administration</a></p>
  <p>OTA: <strong id="ota">--</strong></p>
  <p>Flash capacity: <strong id="flash">--</strong></p>
  <p>Uptime: <strong id="uptime">--</strong></p>
</div>

</main>

<script>
const el = id => document.getElementById(id);

el('brightness').oninput = () => {
  el('level').textContent = el('brightness').value;
};

let editing = false;
for (const id of ['mode', 'color', 'brightness']) {
  el(id).addEventListener('input', () => { editing = true; });
}

const history = {signal:[],ram:[]};

function plot(id, values, value, min, max, color) {

  values.push(value);

  if (values.length > 30) values.shift();

  const canvas = el(id);
  const ctx = canvas.getContext('2d');

  const w = canvas.width;
  const h = canvas.height;

  ctx.clearRect(0,0,w,h);

  ctx.strokeStyle = '#263650';

  for (let i=1;i<4;i++) {
    ctx.beginPath();
    ctx.moveTo(0,h*i/4);
    ctx.lineTo(w,h*i/4);
    ctx.stroke();
  }

  ctx.beginPath();
  ctx.strokeStyle = color;
  ctx.lineWidth = 3;

  values.forEach((v,i) => {

    const x = w*i/29;

    const ratio = Math.max(0,
      Math.min(1,(v-min)/(max-min)));

    const y = h-4-ratio*(h-8);

    if(i===0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  });

  ctx.stroke();
}

function renderStatus(d) {
  el('connection').className = 'online';
  el('connection').textContent = 'Online';
  el('rssi').textContent = d.rssi + ' dBm';
  el('ip').textContent = d.ip;

  plot('signalGraph',history.signal,d.rssi,
       -100,-15,'#4ade80');

  plot('ramGraph',history.ram,d.ram,
       0,358400,'#a78bfa');
  el('ram').textContent =
    (d.ram / 1024).toFixed(0) + ' KB';
  el('psram').textContent =
    (d.psram / 1048576).toFixed(2) + ' MB';
  el('flash').textContent =
    (d.flash / 1048576).toFixed(0) + ' MB';
  el('uptime').textContent = d.uptime + ' seconds';

  el('ota').textContent = !d.ota
    ? 'Locked'
    : d.remaining === -1
      ? 'Unlocked indefinitely'
      : 'Unlocked (' + d.remaining + 's)';

  if (!editing) {
    el('color').value = '#' + d.color;
    el('brightness').value = d.brightness;
    el('level').textContent = d.brightness;
    el('mode').value = d.mode;
  }
}

let retryDelay = 1000;
async function connect() {
  el('connection').textContent = 'Connecting';
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 6000);
  function retry() {
    el('connection').className = '';
    el('connection').textContent = 'Disconnected';
    setTimeout(connect, retryDelay);
    retryDelay = Math.min(15000, retryDelay * 2);
  }
  try {
    const response = await fetch('/api/stream-token', {
      cache: 'no-store', signal: controller.signal
    });
    if (!response.ok) throw new Error();
    const token = await response.text();
    const ws = new WebSocket('ws://' + location.hostname + ':81/ws');
    let watchdog = setTimeout(() => ws.close(), 6000);
    ws.onopen = () => ws.send(token);
    ws.onmessage = event => {
      renderStatus(JSON.parse(event.data));
      retryDelay = 1000;
      clearTimeout(watchdog);
      watchdog = setTimeout(() => ws.close(), 6000);
    };
    ws.onclose = () => {
      clearTimeout(watchdog);
      retry();
    };
  } catch {
    retry();
  } finally {
    clearTimeout(timeout);
  }
}

el('apply').onclick = async () => {
  try {
    const body = new URLSearchParams({
      color:el('color').value.slice(1),
      brightness:el('brightness').value,
      mode:el('mode').value
    });

    const response = await fetch('/api/light', {
      method:'POST',
      headers:{'X-Qirisiti-Control':'1'},
      body
    });

    if (response.ok && body.get('mode') === el('mode').value &&
        body.get('brightness') === el('brightness').value &&
        body.get('color') === el('color').value.slice(1)) editing = false;
    el('message').textContent =
      response.ok ? 'Lighting updated' : 'Update failed';
  } catch {
    el('message').textContent = 'Connection failed';
  }
};

connect();
</script>

</body>
</html>
)HTML";

bool panelAuth() {
  if (panel.authenticate("admin", dashboardPassword)) {
    return true;
  }

  panel.requestAuthentication(DIGEST_AUTH, "Qirisiti");
  return false;
}

void formatStatus(char* json, size_t capacity) {

  long remaining = 0;

  if (otaOpen) {
    if (otaDuration == 0) {
      remaining = -1;
    } else {
      unsigned long elapsed = millis() - otaStarted;
      remaining = elapsed < otaDuration
        ? (otaDuration - elapsed) / 1000UL
        : 0;
    }
  }

  snprintf(json, capacity,
    "{\"ip\":\"%s\",\"rssi\":%ld,"
    "\"ram\":%u,\"psram\":%u,\"flash\":%u,"
    "\"uptime\":%lu,\"ota\":%s,"
    "\"remaining\":%ld,\"color\":\"%06lX\","
    "\"brightness\":%d,\"mode\":\"%s\"}",
    WiFi.localIP().toString().c_str(),
    (long)WiFi.RSSI(),
    ESP.getFreeHeap(),
    ESP.getFreePsram(),
    ESP.getFlashChipSize(),
    millis() / 1000UL,
    otaOpen ? "true" : "false",
    remaining,
    (unsigned long)lightColor,
    brightness,
    lightMode.c_str()
  );
}

#include "Telemetry.h"

void sendSystemStatus() {
  if (!panelAuth()) return;
  char json[512];
  formatStatus(json, sizeof(json));
  panel.sendHeader("Cache-Control", "no-store");
  panel.send(200, "application/json", json);
}

// NVS record v1: mode index, brightness, red, green, blue.
// Keep this order stable across firmware upgrades.
const char* const lightModes[] = {"flow", "solid", "off", "breath", "pulse"};
constexpr size_t modeCount = sizeof(lightModes) / sizeof(lightModes[0]);
constexpr char lightKey[] = "light-v1";

void restoreLighting() {
  Preferences prefs;
  if (!prefs.begin("lighting", true)) return;

  uint8_t data[5];
  bool valid = prefs.isKey(lightKey) &&
               prefs.getBytesLength(lightKey) == sizeof(data) &&
               prefs.getBytes(lightKey, data, sizeof(data)) == sizeof(data);
  prefs.end();
  if (!valid || data[0] >= modeCount || data[1] > 100) return;

  lightMode = lightModes[data[0]];
  brightness = data[1];
  lightColor = (uint32_t(data[2]) << 16) | (uint32_t(data[3]) << 8) | data[4];
}

bool saveLighting(uint8_t mode, uint8_t level, uint32_t color) {
  const uint8_t data[] = {mode, level, uint8_t(color >> 16),
                          uint8_t(color >> 8), uint8_t(color)};
  Preferences prefs;
  if (!prefs.begin("lighting", false)) return false;
  bool saved = prefs.putBytes(lightKey, data, sizeof(data)) == sizeof(data);
  prefs.end();
  return saved;
}

void updateLighting() {
  if (!panelAuth()) return;

  if (panel.header("X-Qirisiti-Control") != "1") {
    panel.send(403, "text/plain", "Forbidden");
    return;
  }

  String mode = panel.arg("mode");
  String color = panel.arg("color");
  String level = panel.arg("brightness");

  size_t index = 0;
  while (index < modeCount && mode != lightModes[index]) ++index;
  if (index == modeCount) {
    panel.send(400, "text/plain", "Invalid mode");
    return;
  }

  if (color.length() != 6 || level.length() == 0 ||
      level.length() > 3) {
    panel.send(400, "text/plain", "Invalid value");
    return;
  }

  for (unsigned int i = 0; i < color.length(); i++) {
    if (!isxdigit(color[i])) {
      panel.send(400, "text/plain", "Invalid color");
      return;
    }
  }

  for (unsigned int i = 0; i < level.length(); i++) {
    if (!isdigit(level[i])) {
      panel.send(400, "text/plain", "Invalid brightness");
      return;
    }
  }

  int value = level.toInt();

  if (value < 0 || value > 100) {
    panel.send(400, "text/plain", "Invalid brightness");
    return;
  }

  uint32_t rgb = strtoul(color.c_str(), nullptr, 16);
  if (mode != lightMode || rgb != lightColor || value != brightness) {
    if (!saveLighting(index, value, rgb)) {
      panel.send(500, "text/plain", "Could not save lighting");
      return;
    }
    lightMode = mode;
    lightColor = rgb;
    brightness = value;
  }

  panel.send(200, "text/plain", "OK");
}

void updateRGB() {
  if (millis() - lastLight < 20) return;
  lastLight = millis();

  int r = 0, g = 0, b = 0;

  if (lightMode == "solid") {
    r = (lightColor >> 16) & 255;
    g = (lightColor >> 8) & 255;
    b = lightColor & 255;

  } else if (lightMode == "flow") {
    float t = millis() / 1800.0f;

    r = 127 + 127 * sin(t);
    g = 127 + 127 * sin(t + 2.094f);
    b = 127 + 127 * sin(t + 4.188f);

  } else if (lightMode == "breath" ||
             lightMode == "pulse") {

    float speed = lightMode == "breath" ? 900.0f : 450.0f;

    float strength =
      (1.0f + sin(millis() / speed)) * 0.5f;

    r = ((lightColor >> 16) & 255) * strength;
    g = ((lightColor >> 8) & 255) * strength;
    b = (lightColor & 255) * strength;
  }

  rgbLedWrite(
    RGB_PIN,
    r * brightness / 100,
    g * brightness / 100,
    b * brightness / 100
  );
}

#include "OtaAdmin.h"

void dashboardSetup() {
  restoreLighting();

  const char* headers[] = {"X-Qirisiti-Control"};
  panel.collectHeaders(headers, 1);

  panel.on("/", HTTP_GET, []() {
    if (!panelAuth()) return;
    panel.send_P(200, "text/html", DASHBOARD);
  });

  panel.on("/api/stream-token", HTTP_GET, telemetry::sendToken);
  panel.on("/api/status", HTTP_GET, sendSystemStatus);
  panel.on("/api/light", HTTP_POST, updateLighting);

  registerOtaAdmin();
}

void dashboardLoop() {

  updateRGB();

  if (WiFi.status() == WL_CONNECTED) {

    if (!panelRunning) {

      if (strlen(dashboardPassword) < 16 ||
          strcmp(dashboardPassword, "YOUR_" "DASHBOARD_PASSWORD") == 0) {
        return;
      }

      panel.begin();
      telemetry::start();
      panelRunning = true;

      Serial0.print("Control Center: http://");
      Serial0.println(WiFi.localIP());
    }

    panel.handleClient();
    telemetry::tick();

  } else if (panelRunning) {

    telemetry::stop();
    panel.stop();
    panelRunning = false;
  }
}
