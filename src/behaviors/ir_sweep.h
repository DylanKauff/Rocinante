// IR sweep: the pan servo swings back and forth nonstop so the beacon sensor keeps scanning.
#pragma once

/// Turn sweeping on (true) or off (false). Off = servo returns to straight ahead. Starts ON.
void irSweepSetEnabled(bool on);

/// true while the servo is sweeping.
bool irSweepEnabled();

/// Move the servo one small step. Call every loop().
void irSweepUpdate();
