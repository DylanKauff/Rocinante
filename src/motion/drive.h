#pragma once

// The ONLY way anything moves the robot. Web control and auto.cpp both call driveSet().
void driveSetup();
void driveSet(float speed, float turn);   // speed: forward (counts/s), turn: + = left, - = right
void driveStop();
void driveUpdate();                       // call every loop(); runs PID at a fixed rate
