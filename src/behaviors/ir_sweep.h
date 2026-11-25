// IR sweep: the pan servo swings back and forth over 180 degrees (centered) so the beacon sensor keeps scanning.
#pragma once

/// Point the servo at the left end of the sweep. Call once in setup(), after irPanSetup().
void irSweepSetup();

/// Turn sweeping on (true) or off (false). Off = servo returns to straight ahead. Starts OFF.
void irSweepSetEnabled(bool on);

/// true while the servo is sweeping.
bool irSweepEnabled();

/// Move the servo one small step. Call every loop().
void irSweepUpdate();
