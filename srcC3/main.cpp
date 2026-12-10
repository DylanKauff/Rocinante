// ESP32-C3 program: 3x VL53L0X ToF (left, front, right) on one I2C bus.
// Every ~100 ms: read all three, print them, and send them to the robot over ESP-NOW (wireless).
// Run:  pio run -e c3 -t upload -t monitor
// Wiring: SDA 6, SCL 7, XSHUT left = GPIO 4, front = GPIO 8, right = GPIO 10.
// All sensors start at address 0x29, so they're turned on one at a time and moved to 0x30 / 0x31 / 0x32.
// A sensor that doesn't answer is skipped and always reads 0 (the others keep working).

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <VL53L0X.h>

constexpr int SDA_PIN = 6;
constexpr int SCL_PIN = 7;
constexpr int XSHUT_LEFT  = 4;    // swapped with front: the sensor on GPIO 8 faces forward (checked on the robot)
constexpr int XSHUT_FRONT = 8;
constexpr int XSHUT_RIGHT = 10;
constexpr uint16_t MAX_MM = 2000;   // readings past this (or timeouts) are sent as 0 = nothing seen

/// The robot's WiFi channel. Must match `.channel` of `web` in srcS2/main.cpp.
constexpr int ROBOT_WIFI_CHANNEL = 6;

/// One message to the robot. Must match TofPacket in srcS2/tof_link.h exactly.
struct TofPacket {
  uint16_t left, front, right;   // mm, 0 = nothing seen
};

const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};   // send to anyone listening

VL53L0X leftSensor, frontSensor, rightSensor;
bool leftOk, frontOk, rightOk;   // false = didn't answer at startup, always reads 0

// Turn one sensor on (release its XSHUT) and move it to its own address. false = not found.
bool startSensor(VL53L0X& sensor, int xshutPin, uint8_t address, const char* name) {
  pinMode(xshutPin, INPUT);   // released: the breakout's pull-up turns the sensor on
  delay(10);
  sensor.setTimeout(500);
  if (!sensor.init()) {
    Serial.printf("%s sensor not found: check its wiring (it will read 0)\n", name);
    return false;
  }
  sensor.setAddress(address);
  return true;
}

// One distance in mm, or 0 if the sensor is missing, timed out, or sees nothing in range.
uint16_t readMm(VL53L0X& sensor, bool ok) {
  if (!ok) return 0;
  uint16_t mm = sensor.readRangeSingleMillimeters();
  if (sensor.timeoutOccurred() || mm > MAX_MM) return 0;
  return mm;
}

void setup() {
  // hold all sensors off before starting I2C
  for (int pin : {XSHUT_LEFT, XSHUT_FRONT, XSHUT_RIGHT}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }

  Serial.begin(115200);
  delay(2000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  leftOk  = startSensor(leftSensor,  XSHUT_LEFT,  0x30, "Left");
  frontOk = startSensor(frontSensor, XSHUT_FRONT, 0x31, "Front");
  rightOk = startSensor(rightSensor, XSHUT_RIGHT, 0x32, "Right");

  // ESP-NOW: WiFi radio on (not joining any network), on the robot's channel
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(ROBOT_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW start FAILED");
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  peer.channel = ROBOT_WIFI_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&peer);

  Serial.println("Sending distances in mm (0 = nothing seen).");
}

void loop() {
  // one sensor at a time so their IR pulses don't confuse each other
  TofPacket packet;
  packet.left  = readMm(leftSensor, leftOk);
  packet.front = readMm(frontSensor, frontOk);
  packet.right = readMm(rightSensor, rightOk);

  esp_err_t sent = esp_now_send(BROADCAST, (const uint8_t*)&packet, sizeof(packet));

  Serial.printf("L %4u  F %4u  R %4u  %s\n", packet.left, packet.front, packet.right,
                sent == ESP_OK ? "sent" : "SEND FAILED");
  delay(50);
}
