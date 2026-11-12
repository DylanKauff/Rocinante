// IR beacon detector: tells whether the beacon is flashing at 25 Hz, 662 Hz, or not seen.
#pragma once

/// Set up the IR input pin and its interrupt. Call once in setup().
void beaconSetup();

/// Recompute the beacon frequency from the latest pulses. Call every loop().
void beaconUpdate();

/// Beacon frequency: 25 (low goal live), 662 (ramp goal live), or 0 (not seen).
int beaconFrequency();
