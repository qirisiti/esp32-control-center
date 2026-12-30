#include <WiFi.h>

#include "Secrets.h"

void setup() {
  Serial0.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial0.println("Connecting to WiFi...");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial0.println("WiFi connected!");

    Serial0.print("IP address: ");
    Serial0.println(WiFi.localIP());

    Serial0.print("Signal strength: ");
    Serial0.print(WiFi.RSSI());
    Serial0.println(" dBm");
  } else {
    Serial0.println("Waiting for connection...");
  }
	Serial0.printf("Flash: %u bytes\n", ESP.getFlashChipSize());
Serial0.printf("PSRAM: %u bytes\n", ESP.getPsramSize());
Serial0.printf("Free PSRAM: %u bytes\n", ESP.getFreePsram());
Serial0.printf("Free RAM: %u bytes\n", ESP.getFreeHeap());
  delay(3000);
}
