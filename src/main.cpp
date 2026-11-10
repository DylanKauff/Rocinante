#include <Arduino.h>
#include "pins.h"
#include "button.h"
#include "tophat.h"

static const unsigned long TOPHAT_PERIOD_MS = 500;   // 2 Hz
static unsigned long lastTophat = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  buttonSetup();
  tophatSetup();
}

void loop() {
  buttonUpdate();

  // Non-blocking timer: talk to the top hat every 500 ms
  if (millis() - lastTophat >= TOPHAT_PERIOD_MS) {
    lastTophat = millis();
    uint8_t presses = buttonTakeCount();
    tophatSend(presses);
    uint8_t health = tophatReceive();
    Serial.printf("sent %u | health %u%s\n", presses, health, health == 0 ? " (DEAD)" : "");
  }

  digitalWrite(PIN_LED, tophatHealth() == 0 ? HIGH : LOW);
}
