// H-bridge motor driver: turns a power number (-1..1) into motor direction + speed.
#pragma once

/// Which wheel. LEFT = 0, RIGHT = 1 (also used as an array index).
enum Wheel { LEFT = 0, RIGHT = 1 };

/// Set up the motor pins as PWM outputs. Call once in setup().
void hbridgeSetup();

/// Drive one motor. power: -1 = full reverse, 0 = stop, 1 = full forward.
void hbridgeSet(Wheel w, float power);

/// Last direction this motor was told to spin: +1 forward, -1 reverse.
int hbridgeDirection(Wheel w);
