#pragma once

// Autonomous behavior (final project). While running, it is "shielded" from tackles.
void autoStart();      // begin autonomous (e.g. match start, or button on web page)
void autoStop();       // hand control back to the web page
bool autoRunning();
void autoUpdate();     // call every loop() while running
