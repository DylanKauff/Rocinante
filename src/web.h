#pragma once
#include "motor.h"

void  webSetup();
void  webUpdate();               // call every loop()
float webTargetSpeed(Wheel w);   // target speed from the page (counts/s)
