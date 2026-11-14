// IR beacon detector (measured by the ItsyBitsy beacon node, read over I2C): 25 Hz, 662 Hz, or not seen.
#pragma once

/// Start I2C to the beacon node. Call once in setup().
void beaconSetup();

/// Ask the beacon node for the latest frequency (every 20 ms). Call every loop().
void beaconUpdate();

/// Beacon frequency: 25 (low goal live), 662 (ramp goal live), or 0 (not seen / node not answering).
int beaconFrequency();
