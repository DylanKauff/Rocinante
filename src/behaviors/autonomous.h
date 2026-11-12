// Autonomous mode: the match plan (find cube -> grab -> score). Shielded from tackles while running.
#pragma once

/// Start autonomous mode (match start, or the Auto button on the web page).
void autonomousStart();

/// Stop autonomous mode and the robot; manual control takes over.
void autonomousStop();

/// true while autonomous mode is running.
bool autonomousRunning();

/// Run one step of the plan. Call every loop() while running.
void autonomousUpdate();
