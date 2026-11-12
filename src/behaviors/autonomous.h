#pragma once

// Autonomous behavior (final project). While running, it is "shielded" from tackles.
void autonomousStart();      // begin autonomous (e.g. match start, or button on web page)
void autonomousStop();       // hand control back to the web page
bool autonomousRunning();
void autonomousUpdate();     // call every loop() while running
