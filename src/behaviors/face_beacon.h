#pragma once

// Behavior: find the IR beacon with the servo-mounted sensor, then turn the robot to face it.
// Reusable: lab42ec3.cpp uses it now, autonomous.cpp can use it in the final project.
void faceBeaconStart();    // begin (or restart)
bool faceBeaconUpdate();   // call every loop(); returns true once facing the beacon
