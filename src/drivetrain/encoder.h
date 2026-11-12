#pragma once
#include "drivetrain/hbridge.h"

void  encoderSetup();
long  encoderCount(Wheel w);   // total signed counts
float encoderSpeed(Wheel w);   // counts per second since last call
