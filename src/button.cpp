#include "button.h"
#include "pins.h"

static const unsigned long DEBOUNCE_MS = 20;

static uint8_t       count = 0;
static int           lastState = HIGH;     // unpressed reads HIGH (pullup)
static unsigned long lastChange = 0;

void buttonSetup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
}

void buttonUpdate() {
  int state = digitalRead(PIN_BUTTON);
  if (state != lastState && millis() - lastChange >= DEBOUNCE_MS) {
    if (state == LOW) count++;             // falling edge = new press
    lastState = state;
    lastChange = millis();
  }
}

uint8_t buttonTakeCount() {
  uint8_t c = count;
  count = 0;
  return c;
}
