#pragma once

#include <esp_random.h>

char otaFormToken[33] = {};

bool otaAdminAuth() {

  if (strlen(otaAdminPassword) < 16 ||
      strcmp(otaAdminPassword,
             "YOUR_" "ADMIN_PASSWORD") == 0) {

    panel.send(503, "text/plain", "Configure admin password");
    return false;
  }

  if (panel.authenticate("ota-admin", otaAdminPassword)) {
    return true;
  }

  panel.requestAuthentication(
    DIGEST_AUTH, "Qirisiti OTA Administration"
  );

  return false;
}

long otaSecondsRemaining() {

  if (!otaOpen) return 0;
  if (otaDuration == 0) return -1;

  unsigned long elapsed = millis() - otaStarted;

  return elapsed < otaDuration
    ? (otaDuration - elapsed) / 1000UL
    : 0;
}

void renderOtaAdmin() {

  if (!otaAdminAuth()) return;

  if (!otaFormToken[0]) {

    snprintf(otaFormToken, sizeof(otaFormToken),
      "%08lx%08lx%08lx%08lx",
      (unsigned long)esp_random(),
      (unsigned long)esp_random(),
      (unsigned long)esp_random(),
      (unsigned long)esp_random());
  }

  String page = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Firmware access · ESP32 Control Center</title>
<style>
*{box-sizing:border-box}
:root{color-scheme:dark;--line:#28384e;--muted:#a4b7ce;--cyan:#51deef}
body{margin:0;background:#090f19;color:#eff6ff;font:15px/1.55 system-ui,sans-serif}
header{background:#0e1623;border-bottom:1px solid var(--line)}
nav,main{width:min(960px,92%);margin:auto}
nav,.row{display:flex;align-items:center;justify-content:space-between;gap:14px}
nav{min-height:74px}
b{font-size:18px;letter-spacing:-.6px}
a{color:var(--cyan);text-decoration:none;font-weight:600}
a:hover{text-decoration:underline}
main{padding:36px 0}
h1,h2,p{margin:0}
h1{font-size:clamp(26px,4vw,36px);letter-spacing:-1px;margin-bottom:22px}
h2{font-size:20px;letter-spacing:-.5px}
p,small{color:var(--muted);font-size:14px}
small{font-size:13px}
.grid{display:grid;grid-template-columns:1fr 1.1fr;gap:18px}
section{border-radius:18px;border:1px solid var(--line);background:#101a29;padding:26px}
#status{--tone:#56e5bc;text-align:center;background:radial-gradient(ellipse at top,#153146,#101a29 78%)}
#status[data-state=open]{--tone:#ffbf68}
#status[data-state=unknown]{--tone:var(--muted)}
.kicker{font:600 12px monospace;letter-spacing:2px;color:var(--cyan)}
.dial{width:188px;aspect-ratio:1;margin:20px auto;border-radius:50%;padding:7px;background:conic-gradient(var(--tone) var(--arc,100%),#263b51 0)}
.face{border-radius:50%;height:100%;background:#0d1a2b;display:grid;align-content:center;justify-items:center;gap:5px}
#state{font-size:21px;color:var(--tone);font-weight:700}
#clock{font:600 24px monospace}
#clock:empty{display:none}
svg{color:var(--tone)}
fieldset{margin:18px 0 10px;padding:0;border:0;min-width:0}
legend{font-size:14px;color:var(--muted);padding:0;margin-bottom:8px}
.options,.actions{display:grid;grid-template-columns:1fr 1fr;gap:10px}
label{position:relative}
input{position:absolute;opacity:0}
label span,button{display:block;padding:13px 6px;border:1px solid #364960;border-radius:10px;text-align:center;background:#0d1725;font:600 14px system-ui;cursor:pointer;color:inherit}
input:checked+span{border-color:var(--cyan);background:#143545;color:var(--cyan)}
input:focus-visible+span,button:focus-visible{outline:3px solid white;outline-offset:2px}
label:hover span,button:hover{filter:brightness(1.2)}
.actions{margin-top:18px}
.primary{background:var(--cyan);color:#071b29;border-color:transparent}
#hint{min-height:44px}
.restart{margin:18px 0;background:#121b29}
.restart button{padding:13px 20px;white-space:nowrap;border-color:#824854;color:#ffadb6;background:#301e2a}
@media(max-width:740px){
.grid{grid-template-columns:1fr}
main{padding:20px 0}
section{padding:19px}
.restart{align-items:stretch;flex-direction:column}
.restart button{width:100%}
nav{font-size:13px;min-height:62px}
b{font-size:15px}
.dial{width:160px;margin:14px auto}
}
</style>
</head>
<body>
<header><nav><b>ESP32 Control Center</b><a href="/">← Dashboard</a></nav></header>
<main>
<div class="kicker">ADMINISTRATION</div>
<h1>Firmware access</h1>
<div class="grid">
<section id="status" data-state="__STATE__">
<div class="kicker">OTA STATUS</div>
<div class="dial" id="dial"><div class="face">
<svg width="32" height="32" viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-width="2" aria-hidden="true">
<rect x="6" y="14" width="20" height="15" rx="4"/><path id="shackle" d="M10 14V9a6 6 0 0 1 12 0v5"/><path d="M16 19v5"/></svg>
<div id="state" role="status">__STATUS__</div>
<div id="clock" role="timer"></div>
</div></div>
<p id="detail">__DETAIL__</p>
</section>
<section>
<h2>Wireless updates</h2>
<p>Allow password-protected firmware uploads on port 3232.</p>
<form id="access" method="POST" action="/ota-admin/control">
<input type="hidden" name="csrf" value="__TOKEN__">
<fieldset><legend>Access duration</legend>
<div class="options">
<label><input type="radio" name="minutes" value="5" checked><span>5 minutes</span></label>
<label><input type="radio" name="minutes" value="30"><span>30 minutes</span></label>
<label><input type="radio" name="minutes" value="60"><span>1 hour</span></label>
<label><input type="radio" name="minutes" value="0"><span>Indefinite</span></label>
</div></fieldset>
<p id="hint">Unlocking starts a new window and replaces any remaining time.</p>
<div class="actions">
<button class="primary" name="action" value="unlock">Unlock OTA</button>
<button name="action" value="lock">Lock now</button>
</div>
</form>
</section>
</div>
<section class="restart row">
<div><h2>Restart device</h2><p>Disconnects clients and locks OTA. Saved lighting settings are kept.</p></div>
<form method="POST" action="/ota-admin/control" onsubmit="return confirm('Restart the ESP32 now? Connections will briefly drop.')">
<input type="hidden" name="csrf" value="__TOKEN__">
<button name="action" value="restart">Restart ESP32</button>
</form>
</section>
<div class="row"><small id="sync">Checking device…</small><a href="/ota-admin/">Refresh status</a></div>
</main>
<script>
const el = id => document.getElementById(id);
const form = el('access');
const hint = el('hint').textContent;
form.onchange = () => {
  el('hint').textContent = form.elements.minutes.value === '0'
    ? 'No automatic timeout. Lock OTA manually after uploading.' : hint;
};
form.onsubmit = event => event.submitter?.value !== 'unlock' ||
  form.elements.minutes.value !== '0' || confirm('Allow uploads without a time limit?');

let sample, received;
function render() {
  const elapsed = Math.floor((performance.now() - received) / 1000);
  const stale = !sample || elapsed >= 10;
  const open = !stale && sample.open;
  const timed = open && sample.remaining >= 0;
  const left = timed ? Math.max(0, sample.remaining - elapsed) : 0;
  const unknown = stale || (timed && !left);
  el('status').dataset.state = unknown ? 'unknown' : open ? 'open' : 'locked';
  el('state').textContent = unknown ? 'Checking' : open ? 'Unlocked' : 'Locked';
  el('shackle').setAttribute('d', unknown ? '' : open ?
    'M10 14V9a6 6 0 0 1 12 0' : 'M10 14V9a6 6 0 0 1 12 0v5');
  el('clock').textContent = timed && left ?
    [Math.floor(left/3600),Math.floor(left/60)%60,left%60]
      .map(n => String(n).padStart(2,'0')).join(':') : '';
  const percent = unknown ? 0 : timed ? Math.min(100,100*left/sample.duration) : 100;
  el('dial').style.setProperty('--arc',percent+'%');
  el('detail').textContent = unknown ? 'Waiting for device confirmation' :
    !open ? 'Firmware uploads disabled' : timed ? 'Time until automatic lock' : 'No automatic timeout';
}
function update(data) {
  sample = data;
  received = performance.now();
  el('sync').textContent = 'Status synced with device';
  render();
}
async function sync() {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), 4000);
  try {
    const res = await fetch('/ota-admin/status',{cache:'no-store',signal:controller.signal});
    if (!res.ok) throw new Error();
    update(await res.json());
  } catch {
    sample = null;
    el('sync').textContent = 'Device unavailable · Retrying';
    render();
  } finally {
    clearTimeout(timer);
    setTimeout(sync, 5000);
  }
}
sync();
setInterval(render, 1000);
</script>
</body>
</html>
)HTML";

  long remaining = otaSecondsRemaining();

  String detail = !otaOpen
    ? "Firmware uploads disabled"
    : remaining == -1
      ? "No automatic timeout"
      : String(remaining) + " seconds remaining";

  page.replace("__STATUS__", otaOpen ? "UNLOCKED" : "LOCKED");
  page.replace("__STATE__", otaOpen ? "open" : "locked");
  page.replace("__DETAIL__", detail);
  page.replace("__TOKEN__", otaFormToken);

  panel.sendHeader("Cache-Control", "no-store");
  panel.send(200, "text/html", page);
}

void sendOtaAdminStatus() {

  if (!otaAdminAuth()) return;

  char json[100];

  snprintf(json, sizeof(json),
    "{\"open\":%s,\"remaining\":%ld,\"duration\":%lu}",
    otaOpen ? "true" : "false",
    otaSecondsRemaining(), otaDuration / 1000UL);

  panel.sendHeader("Cache-Control", "no-store");
  panel.send(200, "application/json", json);
}

void otaAdminReply(bool browserForm, const char* message) {

  if (browserForm) {

    panel.sendHeader("Location", "/ota-admin/");
    panel.send(303, "text/plain", message);

  } else {

    panel.send(200, "text/plain", message);
  }
}

void otaAdminCommand() {

  if (!otaAdminAuth()) return;

  bool browserForm = panel.hasArg("csrf");

  if (browserForm) {

    if (!otaFormToken[0] ||
        panel.arg("csrf") != otaFormToken) {

      panel.send(403, "text/plain", "Invalid security token");
      return;
    }

  } else if (panel.header("X-Qirisiti-Control") != "1") {

    panel.send(403, "text/plain", "Forbidden");
    return;
  }

  String action = panel.arg("action");

  if (action == "restart") {
    if (!browserForm) {
      panel.send(403, "text/plain", "Use the administration form");
      return;
    }
    closeOTA();
    panel.sendHeader("Cache-Control", "no-store");
    panel.send(202, "text/html",
      "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
      "<title>Restarting</title><h2>Restarting ESP32</h2>"
      "<p>Saved settings are preserved. Wait for Wi-Fi to reconnect.</p>"
      "<a href='/'>Return to dashboard</a>"
      "<script>setTimeout(()=>location.replace('/'),8000)</script>");
    // Let TCP deliver the confirmation before resetting the network stack.
    delay(400);
    ESP.restart();
    return;
  }

  if (action == "lock") {

    closeOTA();
    otaAdminReply(browserForm, "OTA locked");
    return;
  }

  if (action != "unlock") {
    panel.send(400, "text/plain", "Invalid action");
    return;
  }

  String minutes = panel.arg("minutes");

  if (minutes != "5" && minutes != "30" &&
      minutes != "60" && minutes != "0") {

    panel.send(400, "text/plain", "Invalid duration");
    return;
  }

  openOTA(minutes.toInt() * 60000UL);

  if (!otaOpen) {
    panel.send(503, "text/plain", "OTA unavailable");
    return;
  }

  otaAdminReply(browserForm, "OTA unlocked");
}

void registerOtaAdmin() {

  panel.on("/ota-admin/", HTTP_GET, renderOtaAdmin);
  panel.on("/ota-admin/status", HTTP_GET, sendOtaAdminStatus);
  panel.on("/ota-admin/control", HTTP_POST, otaAdminCommand);
}
