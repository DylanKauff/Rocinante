// Web control: the robot's own WiFi network + a phone page with drive sliders and beacon readout.
#pragma once

/// Start the "Rocinante" WiFi network and web server. Call once in setup().
void webSetup();

/// Answer page requests. The robot keeps doing the last drive command until a new one arrives. Call every loop().
void webUpdate();
