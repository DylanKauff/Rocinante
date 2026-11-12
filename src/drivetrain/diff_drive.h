// Differential drive: the ONLY way other code moves the robot (speed + turn -> both wheels).
#pragma once

/// Set up motors and encoders. Call once in setup().
void diffDriveSetup();

/// Ask for a motion. speed: forward counts/s. turn: + = left, - = right (counts/s).
void diffDriveSet(float speed, float turn);

/// Stop both wheels.
void diffDriveStop();

/// Run the speed control (PID every 20 ms). Call every loop().
void diffDriveUpdate();
