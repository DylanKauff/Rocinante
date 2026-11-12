#pragma once

// The ONLY way anything moves the robot. Web control and autonomous.cpp both call diffDriveSet().
void diffDriveSetup();
void diffDriveSet(float speed, float turn);   // speed: forward (counts/s), turn: + = left, - = right
void diffDriveStop();
void diffDriveUpdate();                       // call every loop(); runs PID at a fixed rate
