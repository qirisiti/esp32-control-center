
#pragma once

#include <WebServer.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_arduino_version.h>

WebServer panel(80);

const int RGB_PIN = 48;

bool panelRunning = false;
String lightMode = "flow";

uint32_t lightColor = 0x8B5CF6;
int brightness = 25;

unsigned long lastLight = 0;

const char DASHBOARD[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Control Center</title>
<style>
*{box-sizing:border-box}
:root{color-scheme:dark;--line:#243246;--muted:#9baec5;--cyan:#51deef;--bg:#090f19}
body{margin:0;background:var(--bg);color:#eff6ff;font:15px/1.45 system-ui,sans-serif}
header{border-bottom:1px solid var(--line);background:#0e1623}
main,nav{width:min(1140px,92%);margin:auto}
nav,.row,.brand,.links{display:flex;align-items:center;gap:14px}
nav,.row{justify-content:space-between}
nav{min-height:74px}
.brand{font-weight:700;font-size:18px;letter-spacing:-.6px;gap:9px}
.brand svg{color:var(--cyan)}
.links{gap:26px}
a{color:var(--muted);text-decoration:none;font-weight:550;font-size:14px}
a:hover,.action{color:var(--cyan)}
#connection{color:#ffbc69;font-size:13px;font-weight:600}
#connection.online{color:#51e4ae}
#connection:before{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:currentColor;box-shadow:0 0 11px currentColor;margin-right:8px}
main{padding:32px 0 50px}
h1,h2,p{margin:0}
h1{font-size:clamp(26px,3vw,35px);letter-spacing:-1px}
h2{font-size:19px;letter-spacing:-.5px}
small,label,dt,.sub{color:var(--muted);font-size:14px}
.kicker{font:600 11px monospace;color:var(--cyan);letter-spacing:2px}
.grid,.charts,.metrics{display:grid;gap:18px}
.grid{grid-template-columns:1.8fr 1fr}
section,article{min-width:0}
.card{background:#101a29;border:1px solid var(--line);border-radius:18px;padding:24px}
.hero{position:relative;isolation:isolate;overflow:hidden;background:linear-gradient(110deg,#12243a,#10243b 55%,#0c3647);padding:30px}
.hero:before{content:"";position:absolute;inset:0;z-index:-1;background:radial-gradient(#557492 1px,transparent 1px) 0 0/16px 16px;opacity:.35;mask-image:linear-gradient(90deg,transparent 35%,black)}
.board{position:absolute;right:3%;top:4%;height:92%;width:34%;z-index:-1}
.hero h1{margin:6px 0}
.metrics{grid-template-columns:repeat(2,1fr);width:65%;margin:25px 0 0}
dd{margin:4px 0 0;font:600 16px monospace}
.charts{grid-template-columns:1fr 1fr}
#performance{margin:28px 0 14px}
.value{font-size:26px;font-weight:600;margin:6px 0 8px;letter-spacing:-.7px}
canvas{width:100%;height:88px;display:block}
.axis{font:12px monospace;color:var(--muted);margin-top:6px}
#lighting{display:flex;flex-direction:column;gap:18px}
.preview{height:100px;border-radius:13px;display:grid;place-items:center;background:radial-gradient(ellipse at center,var(--glow,#163144),#091220 72%)}
.bulb{width:42px;height:42px;border-radius:50%;background:var(--lamp,#344862);box-shadow:0 0 30px var(--lamp);border:2px solid #ffffff40}
select,button,.picker{border-radius:10px;width:100%;padding:12px 14px;font:inherit;color:inherit;border:1px solid #33445d;background:#0b1422;cursor:pointer}
select,.picker{margin-top:7px}
.picker{padding:7px 12px;justify-content:flex-start;font-family:monospace}
input{cursor:pointer}
input[type=color]{padding:0;width:48px;height:32px;border:0;background:none}
input[type=range]{accent-color:var(--cyan);width:100%;margin:13px 0 0}
button{background:#50ddef;color:#061824;font-weight:700;border:0}
button:hover{filter:brightness(1.1)}
button:disabled{opacity:.5;cursor:wait}
#message{font-size:13px;min-height:19px;text-align:center;color:var(--cyan);margin-top:-9px}
.usage,.device{margin-top:18px}
.device summary{font-size:19px;font-weight:650;cursor:pointer}
.device dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,205px),1fr));gap:20px;margin:20px 0 0}
.device dd{overflow-wrap:anywhere}
.device small{display:block;margin-top:12px}
.meters{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,235px),1fr));gap:24px;margin:18px 0}
.meters strong{font:600 16px monospace;color:var(--accent)}
.meters progress{width:100%;display:block;height:9px;margin:10px 0;accent-color:var(--accent);border:none;border-radius:8px;overflow:hidden;background:#263650}
.meters progress::-webkit-progress-bar{background:#263650}
.meters progress::-webkit-progress-value{background:var(--accent)}
.meters progress::-moz-progress-bar{background:var(--accent)}
#firmware{margin-top:18px;flex-wrap:wrap}
#firmware strong{color:#e2eefc}
.action{padding:10px 16px;border:1px solid #35506a;border-radius:10px}
@media(max-width:930px){.grid{grid-template-columns:1fr}.hero{padding:22px}.links{gap:14px}}
@media(max-width:680px){
nav{flex-wrap:wrap;padding:16px 0}.links{order:3;width:100%;justify-content:space-between}
main{padding:16px 0}.card{padding:17px}.brand{font-size:16px}.metrics{width:100%;margin-top:30px}
.board{height:53%;right:1%}.charts{gap:10px}.charts article{padding:12px}.value{font-size:20px}
small,label,dt,.sub{font-size:13px}dd{font-size:14px}.axis{font-size:10px}
#performance{margin-top:20px}.row{gap:6px}#firmware{gap:14px}
}
@media(max-width:380px){.charts{grid-template-columns:1fr}.brand{font-size:14px}.links a{font-size:12px}}
</style></head>
<body>
<header><nav>
<div class="brand"><svg width="30" height="30" viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-width="2"><rect x="6" y="6" width="20" height="20" rx="4"/><path d="M11 2v4m5-4v4m5-4v4M11 26v4m5-4v4m5-4v4M2 11h4m-4 5h4m-4 5h4m20-10h4m-4 5h4m-4 5h4"/><rect x="12" y="12" width="8" height="8" rx="1"/></svg>ESP32 Control Center</div>
<div class="links"><a href="#overview">Overview</a><a href="#performance">Performance</a><a href="#lighting">Lighting</a><a href="#firmware">Firmware</a></div>
<span id="connection" role="status">Connecting</span>
</nav></header>
<main>
<div class="grid">
<section>
<article id="overview" class="card hero">
<svg class="board" viewBox="0 0 240 240" aria-hidden="true">
<defs>
<pattern id="pins" width="18" height="11" patternUnits="userSpaceOnUse"><circle cx="9" cy="5.5" r="3" fill="#082436" stroke="#94cbd2" stroke-width="1.5"/></pattern>
<linearGradient id="metal" x2="1" y2="1"><stop stop-color="#bcdcea"/><stop offset="1" stop-color="#5185a1"/></linearGradient>
</defs>
<g transform="translate(120 120) rotate(24) translate(-56 -101)">
<rect y="5" width="112" height="202" rx="9" fill="#061322"/>
<rect width="112" height="202" rx="9" fill="#114059" stroke="#4392ac"/>
<path d="M23 39H16v83h19v38h16M88 49h9v75H74v39M79 90v37H48v14" fill="none" stroke="#22869d" stroke-width="2"/>
<path fill="url(#pins)" d="M0 5h18v192H0zM90 5h18v192H90z"/>
<rect x="24" y="6" width="64" height="106" rx="3" fill="#092334"/>
<path d="M31 28V12h8v12h8V12h8v12h8V12h8v16h9" stroke="#e9bc79" stroke-width="3" fill="none"/>
<rect x="25" y="34" width="62" height="76" rx="3" fill="url(#metal)"/>
<text x="56" y="69" text-anchor="middle" fill="#173c53" font-family="monospace" font-weight="bold" font-size="12">ESP32</text>
<text x="56" y="83" text-anchor="middle" fill="#173c53" font-family="monospace" font-size="10">S3</text>
<path d="M25 122h12v7H25zM25 136h12v7H25zM75 140h9v13h-9z" fill="#b2bec4"/>
<rect x="44" y="133" width="22" height="22" fill="#071925"/>
<circle cx="79" cy="121" r="6" fill="#53e1ee" id="led"/>
<path d="M21 168h16v17H21zM74 168h16v17H74zM41 179h29v26H41z" fill="url(#metal)"/>
<circle cx="29" cy="176" r="5" fill="#092334"/><circle cx="82" cy="176" r="5" fill="#092334"/>
</g></svg>
<div class="kicker">DEVICE OVERVIEW</div>
<h1>ESP32-S3</h1><p class="sub">Local IP &nbsp; <span id="ip">—</span></p>
<dl class="metrics"><div><dt>Uptime</dt><dd id="uptime">—</dd></div>
<div><dt>Flash capacity</dt><dd id="flash">—</dd></div>
<div><dt>Free PSRAM</dt><dd id="psram">—</dd></div>
<div><dt>CPU frequency</dt><dd id="cpu">—</dd></div></dl>
</article>
<div id="performance" class="row"><h2>Performance</h2><small>Last 30 samples</small></div>
<div class="charts">
<article class="card"><small>Wi-Fi signal</small><div class="value" id="rssi">—</div>
<canvas id="signalGraph" width="480" height="176" aria-label="Wi-Fi signal history"></canvas>
<div class="row axis"><span>−100 to −15 dBm</span><span>Now</span></div></article>
<article class="card"><small>Free RAM</small><div class="value" id="ram">—</div>
<canvas id="ramGraph" width="480" height="176" aria-label="Free memory history"></canvas>
<div class="row axis"><span id="ramScale">—</span><span>Now</span></div></article>
</div>
</section>
<section class="card" id="lighting">
<div class="row"><h2>Lighting</h2><small>RGB · GPIO 48</small></div>
<div class="preview" id="preview"><div class="bulb"></div></div>
<label>Effect<select id="mode"><option value="flow">Rainbow flow</option><option value="solid">Solid color</option><option value="breath">Breathing</option><option value="pulse">Soft pulse</option><option value="off">Off</option></select></label>
<label>Color<span class="picker row"><input type="color" id="color" value="#8b5cf6"><span id="hex">#8B5CF6</span></span></label>
<label><span class="row">Brightness<span><span id="level">—</span>%</span></span>
<input type="range" id="brightness" min="0" max="100" value="25"></label>
<button id="apply" disabled>Apply lighting</button>
<div id="message" role="status">Waiting for device</div>
</section></div>
<section class="card usage">
<h2>Storage &amp; memory usage</h2>
<div class="meters">
<div style="--accent:#51deef">
<div class="row">Firmware slot<strong id="appPercent">—</strong></div>
<progress aria-label="Firmware slot used" id="appMeter" max="100" value="0"></progress>
<small id="appBytes">Waiting for device</small>
</div>
<div style="--accent:#b99cff">
<div class="row">Internal heap<strong id="internalPercent">—</strong></div>
<progress aria-label="Internal heap used" id="internalMeter" max="100" value="0"></progress>
<small id="internalBytes">Waiting for device</small>
</div>
<div style="--accent:#56e5bc">
<div class="row">PSRAM<strong id="externalPercent">—</strong></div>
<progress aria-label="PSRAM used" id="externalMeter" max="100" value="0"></progress>
<small id="externalBytes">Waiting for device</small>
</div>
</div>
<p class="sub">Firmware usage measures the running app against its own partition. Other flash partitions are reserved for updates and data.</p>
</section>
<details class="card device" id="device">
<summary>Device information</summary>
<small id="deviceStatus" role="status">Open to load hardware details</small>
<dl>
<div><dt>Chip model</dt><dd id="model">—</dd></div>
<div><dt>Revision</dt><dd id="revision">—</dd></div>
<div><dt>CPU cores</dt><dd id="cores">—</dd></div>
<div><dt>Wi-Fi MAC</dt><dd id="mac">—</dd></div>
<div><dt>Flash clock</dt><dd id="flashClock">—</dd></div>
<div><dt>Active OTA slot</dt><dd id="slot">—</dd></div>
<div><dt>Arduino-ESP32</dt><dd id="coreVersion">—</dd></div>
<div><dt>Firmware build</dt><dd id="built">—</dd></div>
</dl>
</details>
<section class="card row" id="firmware">
<div><h2>Firmware &amp; restart</h2><p class="sub">OTA access &nbsp; <strong id="ota">—</strong></p></div>
<a class="action" href="/ota-admin/">Open administration ↗</a>
</section>
</main>
<script>
const el = id => document.getElementById(id);

async function loadDevice() {
  if (!el('device').open) return;
  const status = el('deviceStatus');
  const fields = ['model','revision','cores','mac','flashClock','slot','coreVersion','built'];
  for (const key of fields) el(key).textContent = '—';
  status.textContent = 'Reading device information…';
  try {
    const response = await fetch('/api/device', {cache:'no-store'});
    if (!response.ok) throw new Error();
    const data = await response.json();
    for (const key of fields) el(key).textContent = data[key] ?? '—';
    status.textContent = 'Hide the MAC address before sharing screenshots.';
  } catch {
    status.textContent = 'Device unavailable. Close and reopen this panel to retry.';
  }
}
el('device').ontoggle = loadDevice;

let editing = false;
let ready = false;
function preview() {
  const mode = el('mode').value;
  const color = el('color').value;
  const level = el('brightness').value;
  el('level').textContent = level;
  el('hex').textContent = color.toUpperCase();
  const lamp = mode === 'off' || Number(level) === 0 ? '#243143' :
    mode === 'flow' ? 'conic-gradient(#ff697d,#fac86a,#49e8b1,#509fff,#cd83ff,#ff697d)' : color;
  el('preview').style.setProperty('--lamp', lamp);
  el('preview').style.setProperty('--glow', mode === 'off' || !Number(level) ?
    '#152638' : (mode === 'flow' ? '#498edb' : color) +
    Math.round(40 + level * 1.5).toString(16));
  el('led').style.fill = mode === 'flow' && Number(level) ? '#51deef' : lamp;
}
for (const id of ['mode', 'color', 'brightness']) {
  el(id).addEventListener('input', () => {
    editing = true;
    el('message').textContent = 'Unsaved changes';
    preview();
  });
}

const samples = {signal:[],ram:[]};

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

    const x = (w-10)*(30-values.length+i)/29+5;

    const ratio = Math.max(0,
      Math.min(1,(v-min)/(max-min)));

    const y = h-4-ratio*(h-8);

    if(i === values.length-1) {
      ctx.fillStyle = color;
      ctx.fillRect(x-4,y-4,8,8);
    }
    if(i===0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  });

  ctx.stroke();
}

function usage(id, used, total) {
  const available = Number.isFinite(used) && Number.isFinite(total) &&
    total > 0 && used >= 0 && used <= total;
  const percent = available ? 100 * used / total : 0;
  el(id + 'Meter').value = percent;
  el(id + 'Percent').textContent = available ? percent.toFixed(1) + '%' : '—';
  const size = bytes => bytes >= 1048576 ?
    (bytes / 1048576).toFixed(2) + ' MiB' : (bytes / 1024).toFixed(1) + ' KiB';
  el(id + 'Bytes').textContent = available ?
    size(used) + ' of ' + size(total) + ' used' : 'Unavailable';
}

function renderStatus(d) {
  usage('app', d.appBytes || NaN, d.appCapacity);
  usage('internal', d.heap - d.ram, d.heap);
  usage('external', d.psramTotal - d.psram, d.psramTotal);
  el('connection').className = 'online';
  el('connection').textContent = 'Online';
  el('rssi').textContent = d.rssi + ' dBm';
  el('ip').textContent = d.ip;

  plot('signalGraph',samples.signal,d.rssi,
       -100,-15,'#4ade80');

  const ceiling = Math.ceil(Math.max(d.heap || 0,d.ram,...samples.ram)/65536)*64 || 64;
  plot('ramGraph',samples.ram,d.ram, 0,ceiling*1024,'#a78bfa');
  el('ramScale').textContent = '0 to ' + ceiling + ' KiB';
  el('ram').textContent =
    (d.ram / 1024).toFixed(0) + ' KiB';
  el('psram').textContent =
    (d.psram / 1048576).toFixed(2) + ' MiB';
  el('flash').textContent =
    (d.flash / 1048576).toFixed(0) + ' MiB';
  el('cpu').textContent = d.cpu + ' MHz';
  const t = d.uptime;
  el('uptime').textContent = (t >= 86400 ? Math.floor(t/86400)+'d ' : '') +
    [Math.floor(t/3600)%24,Math.floor(t/60)%60,t%60]
      .map(v => String(v).padStart(2,'0')).join(':');
  if (!ready) {
    ready = true;
    el('apply').disabled = false;
    if (!editing) el('message').textContent = 'Settings synced';
  }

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
    preview();
  }
}

let retryDelay = 1000;
async function connect() {
  el('connection').textContent = 'Connecting';
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 6000);
  function retry() {
    ready = false;
    el('apply').disabled = true;
    el('ota').textContent = 'Unknown';
    el('message').textContent = editing ? 'Unsaved changes' : 'Waiting for device';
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

  // The running image and its slot stay fixed until reboot.
  static const esp_partition_t* app = esp_ota_get_running_partition();
  static const uint32_t imageBytes = ESP.getSketchSize();
  snprintf(json, capacity,
    "{\"ip\":\"%s\",\"rssi\":%ld,"
    "\"ram\":%u,\"psram\":%u,\"flash\":%u,"
    "\"appBytes\":%u,\"appCapacity\":%u,\"psramTotal\":%u,"
    "\"cpu\":%u,\"heap\":%u,\"uptime\":%lu,\"ota\":%s,"
    "\"remaining\":%ld,\"color\":\"%06lX\","
    "\"brightness\":%d,\"mode\":\"%s\"}",
    WiFi.localIP().toString().c_str(),
    (long)WiFi.RSSI(),
    ESP.getFreeHeap(),
    ESP.getFreePsram(),
    ESP.getFlashChipSize(),
    imageBytes, app ? (unsigned)app->size : 0U, ESP.getPsramSize(),
    ESP.getCpuFreqMHz(), ESP.getHeapSize(),
    millis() / 1000UL,
    otaOpen ? "true" : "false",
    remaining,
    (unsigned long)lightColor,
    brightness,
    lightMode.c_str()
  );
}

#include "Telemetry.h"

void sendDeviceInfo() {
  if (!panelAuth()) return;
  const esp_partition_t* app = esp_ota_get_running_partition();
  const unsigned revision = ESP.getChipRevision();
  char json[384];
  int length = snprintf(json, sizeof(json),
    "{\"model\":\"%s\",\"revision\":\"v%u.%u\",\"cores\":%u,"
    "\"mac\":\"%s\",\"flashClock\":\"%u MHz\",\"slot\":\"%s\","
    "\"coreVersion\":\"%u.%u.%u\",\"built\":\"%s %s\"}",
    ESP.getChipModel(), revision / 100, revision % 100, (unsigned)ESP.getChipCores(),
    WiFi.macAddress().c_str(), (unsigned)(ESP.getFlashChipSpeed() / 1000000),
    app ? app->label : "Unknown",
    (unsigned)ESP_ARDUINO_VERSION_MAJOR, (unsigned)ESP_ARDUINO_VERSION_MINOR,
    (unsigned)ESP_ARDUINO_VERSION_PATCH, __DATE__, __TIME__);
  panel.sendHeader("Cache-Control", "no-store");
  if (length < 0 || length >= (int)sizeof(json)) {
    panel.send(500, "text/plain", "Device information unavailable");
    return;
  }
  panel.send(200, "application/json", json);
}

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
  panel.on("/api/device", HTTP_GET, sendDeviceInfo);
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
