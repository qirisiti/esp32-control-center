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
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">

<title>ESP32 Control Center | OTA Administration</title>

<style>
*{box-sizing:border-box}
body{
  background:#090f19;
  color:#e8edf7;
  font-family:system-ui,sans-serif;
  margin:0;
}
main{max-width:600px;margin:auto;padding:24px}
h1{letter-spacing:-.5px;font-size:24px}
small{color:#8492aa}
.card{
  background:#101a29;
  border:1px solid #263650;
  border-radius:16px;
  padding:24px;
  margin:20px 0;
}
button,select{
  width:100%;
  font:inherit;
  padding:15px;
  margin-top:12px;
  border:1px solid #33445c;
  border-radius:10px;
  color:white;
  background:#1b293e;
}
button{
  cursor:pointer;
  touch-action:manipulation;
}
.unlock{background:#50ddef;color:#061824;font-weight:700}
.lock{background:#a12e40}
a{color:#51deef}
.status{font-weight:bold;font-size:24px}
</style>

</head>
<body>
<main>

<h1>ESP32 Control Center</h1>
<small>Firmware &amp; restart</small>

<div class="card">
  <small>OTA status</small>

  <p class="status" style="color:__STATUS_COLOR__">
    __STATUS__
  </p>

  <p>__DETAIL__</p>

  <a href="/ota-admin/">Refresh status</a>
</div>

<div class="card">

  <form method="POST" action="/ota-admin/control">

    <input type="hidden" name="csrf"
           value="__TOKEN__">

    <label>Access duration</label>

    <select name="minutes">
      <option value="5">5 minutes</option>
      <option value="30">30 minutes</option>
      <option value="60">1 hour</option>
      <option value="0">Indefinite</option>
    </select>

    <button type="submit"
            name="action"
            value="unlock"
            class="unlock">
      Unlock OTA
    </button>

    <button type="submit"
            name="action"
            value="lock"
            class="lock">
      Lock OTA
    </button>

  </form>

  <small>Indefinite mode remains exposed until locked,
  disconnected or restarted.</small>

</div>

<div class="card">
  <h2>Device</h2>
  <p>Restart the ESP32 and lock OTA. Saved lighting settings will be kept.</p>
  <form method="POST" action="/ota-admin/control"
        onsubmit="return confirm('Restart the ESP32 now? Connections will briefly drop.')">
    <input type="hidden" name="csrf" value="__TOKEN__">
    <button class="lock" type="submit" name="action" value="restart">Restart ESP32</button>
  </form>
</div>

<a href="/">Return to Control Center</a>

</main>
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
  page.replace("__STATUS_COLOR__", otaOpen ? "#fbbf24" : "#4ade80");
  page.replace("__DETAIL__", detail);
  page.replace("__TOKEN__", otaFormToken);

  panel.sendHeader("Cache-Control", "no-store");
  panel.send(200, "text/html", page);
}

void sendOtaAdminStatus() {

  if (!otaAdminAuth()) return;

  char json[100];

  snprintf(json, sizeof(json),
    "{\"open\":%s,\"remaining\":%ld}",
    otaOpen ? "true" : "false",
    otaSecondsRemaining());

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
