#pragma once
#include <Arduino.h>

// Counts button presses (HIGH -> LOW edges, pin uses INPUT_PULLUP).
void    buttonSetup();
void    buttonUpdate();      // call every loop()
uint8_t buttonTakeCount();   // returns presses since last call, then resets to 0
