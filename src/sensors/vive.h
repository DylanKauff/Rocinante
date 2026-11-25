// Vive position: one photodiode circuit reads the lighthouse sweeps -> (x, y) on the field.
#pragma once
#include <Arduino.h>

/// Set up the Vive input pin and its interrupt. Call once in setup().
void viveSetup();

/// Read + filter the latest position (re-syncs if lost), print "x .. y .." 5x/s. Call every loop().
void viveUpdate();

/// true when the last reading was a good position.
bool viveValid();

/// Filtered x position (raw Vive units, ~1000..8000). 0 when not valid.
uint16_t viveX();

/// Filtered y position (raw Vive units, ~1000..8000). 0 when not valid.
uint16_t viveY();
