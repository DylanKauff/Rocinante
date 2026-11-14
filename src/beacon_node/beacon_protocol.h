// I2C "language" between the ESP32 and the ItsyBitsy 32u4 beacon node. Used by BOTH boards.
#pragma once
#include <stdint.h>

/// I2C address of the ItsyBitsy beacon node.
static const uint8_t BEACON_NODE_ADDR = 0x30;

/// ESP32 -> node: move the servo. Message = [CMD_SERVO_US, pulse low byte, pulse high byte] (pulse in us).
static const uint8_t CMD_SERVO_US = 0x01;

/// node -> ESP32 (when asked): 2 bytes = beacon frequency 0 / 25 / 662, low byte first.
static const uint8_t BEACON_REPLY_LEN = 2;
