#include <Arduino.h>

#define LED_PIN 48

void setup() {
}

void loop() {
  float t = millis() / 1800.0;

  int r = 40 + 40 * sin(t);
  int g = 40 + 40 * sin(t + 2.094);
  int b = 40 + 40 * sin(t + 4.188);

  rgbLedWrite(LED_PIN, r, g, b);

  delay(15);
}
