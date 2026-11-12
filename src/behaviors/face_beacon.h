// Face-beacon behavior: find the beacon with the IR pan servo, then turn the robot to face it.
#pragma once

/// Start (or restart) the search. The robot stops and the servo begins sweeping.
void faceBeaconStart();

/// Run one step. Call every loop(). Returns true once the robot faces the beacon.
bool faceBeaconUpdate();
