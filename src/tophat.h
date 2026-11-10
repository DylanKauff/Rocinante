#pragma once
#include <Arduino.h>

// Talks to the MEAM510 top hat over I2C.
void    tophatSetup();
void    tophatSend(uint8_t data);   // send presses/packets since last send
uint8_t tophatReceive();            // ask for health (0 = dead)
uint8_t tophatHealth();             // last known health
