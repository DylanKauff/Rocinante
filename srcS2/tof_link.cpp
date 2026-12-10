#include <WiFi.h>
#include <esp_now.h>
#include "tof_link.h"

// Written by onReceive (runs in the WiFi task), read by update() (runs in loop()).
// The lock stops update() from reading half of an old message and half of a new one.
static TofPacket newest;
static unsigned long newestMs = 0;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static VivePacket newestVive = {};
static unsigned long newestViveMs = 0;

// Called by ESP-NOW for every message that arrives. Its size says which kind it is.
static void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len == sizeof(VivePacket)) {   // the Vives
    portENTER_CRITICAL(&lock);
    memcpy(&newestVive, data, sizeof(VivePacket));
    newestViveMs = millis();
    portEXIT_CRITICAL(&lock);
    return;
  }
  if (len != sizeof(TofPacket)) return;   // not one of ours
  portENTER_CRITICAL(&lock);
  memcpy(&newest, data, sizeof(TofPacket));
  newestMs = millis();
  portEXIT_CRITICAL(&lock);
}

void TofLink::begin() {
  if (esp_now_init() != ESP_OK) {
    Serial.println("TofLink: ESP-NOW start FAILED");
    return;
  }
  esp_now_register_recv_cb(onReceive);
  Serial.println("TofLink: listening for the C3");
}

void TofLink::update() {
  portENTER_CRITICAL(&lock);
  left = newest.left;
  front = newest.front;
  right = newest.right;
  lastMs = newestMs;
  portEXIT_CRITICAL(&lock);
}

void viveFromC3(bool left, uint16_t& x, uint16_t& y, uint32_t& seq, unsigned long& ms) {
  portENTER_CRITICAL(&lock);
  x = left ? newestVive.leftX : newestVive.rightX;
  y = left ? newestVive.leftY : newestVive.rightY;
  seq = newestVive.seq;
  ms = newestViveMs;
  portEXIT_CRITICAL(&lock);
}
