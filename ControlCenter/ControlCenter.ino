
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>

#include "Secrets.h"

// OTA configuration
const unsigned long OTA_WINDOW = 300000UL;

unsigned long otaDuration = OTA_WINDOW;
unsigned long otaStarted = 0;
unsigned long lastReport = 0;

bool otaOpen = false;

// Unlock OTA
void openOTA(unsigned long duration) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial0.println("WiFi unavailable");
    return;
  }

  if (strlen(otaPassword) < 16 ||
      strcmp(otaPassword, "YOUR_OTA_PASSWORD") == 0) {
    Serial0.println("Set a strong OTA password first");
    return;
  }

  if (!otaOpen) {
    ArduinoOTA.begin();
  }

  otaOpen = true;
  otaStarted = millis();
  otaDuration = duration;

  Serial0.println("==============================");

  if (duration == 0) {
    Serial0.println("OTA UNLOCKED INDEFINITELY");
  } else {
    Serial0.printf(
      "OTA UNLOCKED FOR %lu MINUTES\n",
      duration / 60000UL
    );
  }

  Serial0.print("IP: ");
  Serial0.println(WiFi.localIP());
  Serial0.println("==============================");
}

// Lock OTA
void closeOTA() {

  if (!otaOpen) return;

  ArduinoOTA.end();
  otaOpen = false;

  Serial0.println("OTA LOCKED");
}

// Physical BOOT button activation
void checkButton() {

  static bool previous = false;
  static bool triggered = false;
  static unsigned long pressedAt = 0;

  bool pressed = digitalRead(BOOT_PIN) == LOW;

  if (pressed && !previous) {
    pressedAt = millis();
    triggered = false;
  }

  if (pressed && !triggered &&
      millis() - pressedAt >= 2000UL) {

    triggered = true;
    openOTA(OTA_WINDOW);
  }

  previous = pressed;
}

// USB terminal commands
void checkCommands() {

  while (Serial0.available()) {

    char command = Serial0.read();

    switch (command) {

      case 'U':
        openOTA(300000UL);
        break;

      case 'L':
        openOTA(1800000UL);
        break;

      case 'H':
        openOTA(3600000UL);
        break;

      case 'I':
        openOTA(0);
        break;

      case 'X':
        closeOTA();
        break;

      case '?':
        Serial0.println("U - Unlock for 5 minutes");
        Serial0.println("L - Unlock for 30 minutes");
        Serial0.println("H - Unlock for 1 hour");
        Serial0.println("I - Unlock indefinitely");
        Serial0.println("X - Lock immediately");
        break;
    }
  }
}

// System status
void printStatus() {

  Serial0.println("------------------------------");
  Serial0.println("QIRISITI SECURE OTA v2");

  Serial0.print("IP: ");
  Serial0.println(WiFi.localIP());

  Serial0.printf("WiFi signal: %d dBm\n", WiFi.RSSI());

  if (!otaOpen) {

    Serial0.println("OTA: LOCKED");

  } else if (otaDuration == 0) {

    Serial0.println("OTA: UNLOCKED INDEFINITELY");

  } else {

    unsigned long elapsed = millis() - otaStarted;

    unsigned long remaining =
      elapsed < otaDuration
      ? (otaDuration - elapsed) / 1000UL
      : 0;

    Serial0.printf(
      "OTA: UNLOCKED (%lu seconds remaining)\n",
      remaining
    );
  }

  Serial0.printf("Free RAM: %u bytes\n", ESP.getFreeHeap());
  Serial0.printf("Free PSRAM: %u bytes\n", ESP.getFreePsram());

  Serial0.println("------------------------------");
}

// Startup
#include "Dashboard.h"

void setup() {

  Serial0.begin(115200);
  dashboardSetup();

  // BOOT_PIN is already defined by ESP32 Core 4.0
  pinMode(BOOT_PIN, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  ArduinoOTA.setHostname("qirisiti");
  ArduinoOTA.setPort(3232);
  ArduinoOTA.setPassword(otaPassword);

  ArduinoOTA.onStart([]() {
    Serial0.println("Authenticated update started");
  });

  ArduinoOTA.onEnd([]() {
    Serial0.println("Firmware update successful");
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial0.printf("OTA error: %u\n", (unsigned)error);
  });

  Serial0.println("QIRISITI SECURE OTA v2");
  Serial0.println("OTA LOCKED BY DEFAULT");
  Serial0.println("Press ? for available commands");
}

// Main loop
void loop() {

  checkButton();
  checkCommands();

  if (otaOpen) {

    if ((otaDuration != 0 &&
         millis() - otaStarted >= otaDuration) ||
         WiFi.status() != WL_CONNECTED) {

      closeOTA();

    } else {

      ArduinoOTA.handle();
    }
  }

  if (millis() - lastReport >= 5000UL) {

    lastReport = millis();
    printStatus();
  }

  dashboardLoop();
  delay(5);
}
