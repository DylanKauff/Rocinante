// What the two boards must agree on: the WiFi network + channel, and the messages the C3 sends the robot (ESP-NOW).
// Both programs include this file, so they can't drift apart. Changed something here? Flash BOTH boards.
#pragma once
#include <stdint.h>

constexpr const char* ROBOT_SSID = "Rocinante";   ///< The robot's WiFi network. The C3 looks for it to find the robot.
constexpr int ROBOT_WIFI_CHANNEL = 11;            ///< WiFi channel (1-13; 1, 6, 11 don't overlap each other).

/// ToF distances, ~10 times a second.
struct TofPacket {
  uint16_t left, front, right;   // mm, 0 = nothing seen
};

/// Both Vives' raw readings, 50 times a second.
struct VivePacket {
  uint32_t seq;                            // counts up by 1 every message (new reading?)
  uint16_t leftX, leftY, rightX, rightY;   // raw Vive units, 0 = that Vive sees no light
};
