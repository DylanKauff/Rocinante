#pragma once

// Behavior: spin in place until the robot is pointing at the IR beacon.
// Reusable: lab42ec3.cpp uses it now, auto.cpp can use it in the final project.
void faceBeaconStart();    // begin (or restart) the search
bool faceBeaconUpdate();   // call every loop(); returns true once facing the beacon
