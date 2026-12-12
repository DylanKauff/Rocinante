// ESP32-C3 program: 3x VL53L0X ToF (left, front, right) on one I2C bus, AND the robot's two Vives.
// ToF, in loop(), nonstop (~100 ms per round): read all three, smooth each with a median of its last SAMPLES
// readings, print them, and send the smoothed values to the robot over ESP-NOW (wireless).
// Vives, in their own task, every VIVE_SEND_MS: decode both (lib/vive510) and send their raw x / y to the robot.
// The robot does the Vive filtering + pose, same as when the Vives were wired to it.
// Run:  pio run -e c3 -t upload -t monitor
// Wiring: SDA 6, SCL 7, XSHUT left = GPIO 4, front = GPIO 8, right = GPIO 10.
//         Vive back-left = GPIO 0, Vive back-right = GPIO 1.
// All sensors start at address 0x29, so they're turned on one at a time and moved to 0x30 / 0x31 / 0x32.
// A sensor that doesn't answer is skipped and always reads 0 (the others keep working).

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <VL53L0X.h>
#include "vive510.h"

constexpr int SDA_PIN = 6;
constexpr int SCL_PIN = 7;
constexpr int XSHUT_LEFT  = 4;    // swapped with front: the sensor on GPIO 8 faces forward (checked on the robot)
constexpr int XSHUT_FRONT = 8;
constexpr int XSHUT_RIGHT = 10;
constexpr uint16_t MAX_MM = 2000;   // readings past this (or timeouts) are sent as 0 = nothing seen
constexpr int VIVE_LEFT_PIN  = 0;   // back-left Vive circuit (was robot pin 22)
constexpr int VIVE_RIGHT_PIN = 1;   // back-right Vive circuit (was robot pin 23)
constexpr unsigned long VIVE_SEND_MS = 20;    // send the Vives this often (ms) = 50 times a second
constexpr unsigned long VIVE_STALE_MS = 50;   // no new sweep for this long = that Vive is blocked: send 0
constexpr int SAMPLES = 5;          // readings per sensor for the median (odd: 3, 5, 7). 1 = no smoothing. Laggy? lower

/// The robot's WiFi channel. Must match `.channel` of `web` in srcS2/main.cpp.
constexpr int ROBOT_WIFI_CHANNEL = 11;

/// One message to the robot. Must match TofPacket in srcS2/tof_link.h exactly.
struct TofPacket {
  uint16_t left, front, right;   // mm, 0 = nothing seen
};

/// Both Vives' raw readings. Must match VivePacket in srcS2/tof_link.h exactly.
struct VivePacket {
  uint32_t seq;                            // counts up by 1 every message
  uint16_t leftX, leftY, rightX, rightY;   // raw Vive units, 0 = that Vive sees no light
};

const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};   // send to anyone listening

// Sending straight to the robot (not broadcast) = the WiFi hardware checks each message arrived and resends it
// if not. The C3 finds the robot's address by looking for its WiFi network (ROBOT_SSID) on ROBOT_WIFI_CHANNEL.
// Until it's found (robot off / not started yet), messages are broadcast, and it keeps looking every 5 s.
const char* ROBOT_SSID = "Rocinante";   // must match `.ssid` of `web` in srcS2/main.cpp
uint8_t robotMac[6];
volatile bool haveRobot = false;
const uint8_t* target() { return haveRobot ? robotMac : BROADCAST; }

// Look for the robot's network once (~0.2 s, only our channel). Found -> send to it from now on.
void findRobot() {
  int n = WiFi.scanNetworks(false, false, false, 200, ROBOT_WIFI_CHANNEL);
  for (int i = 0; i < n && !haveRobot; i++) {
    if (WiFi.SSID(i) != ROBOT_SSID) continue;
    memcpy(robotMac, WiFi.BSSID(i), 6);
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, robotMac, 6);
    peer.channel = ROBOT_WIFI_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    if (esp_now_add_peer(&peer) == ESP_OK) {
      haveRobot = true;
      Serial.printf("Found the robot (%02X:%02X:%02X:%02X:%02X:%02X): sending straight to it\n", robotMac[0],
                    robotMac[1], robotMac[2], robotMac[3], robotMac[4], robotMac[5]);
    }
  }
  WiFi.scanDelete();
  esp_wifi_set_channel(ROBOT_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);   // back on the robot's channel
  if (!haveRobot) Serial.println("Robot's WiFi not found yet: broadcasting, looking again in 5 s");
}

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

/// Smooths one sensor with a MEDIAN: keeps its last SAMPLES readings, sorts them, and returns the middle one.
/// One or two wild readings out of 5 end up at the ends of the sorted list, so they never get through.
/// A reading of 0 means "nothing seen": if half or more of the readings are 0 the result is 0,
/// otherwise the 0s are treated as glitches and the median is taken of the real readings only.
struct TofFilter {
  uint16_t hist[SAMPLES] = {0};
  int count = 0;   // readings stored so far (up to SAMPLES)
  int next = 0;    // where the next reading goes

  uint16_t add(uint16_t mm) {
    // store it (the oldest reading gets overwritten once the history is full)
    hist[next] = mm;
    next = (next + 1) % SAMPLES;
    if (count < SAMPLES) count++;

    // collect the real readings (not 0)
    uint16_t vals[SAMPLES];
    int n = 0;
    for (int i = 0; i < count; i++)
      if (hist[i] != 0) vals[n++] = hist[i];
    if (n * 2 <= count) return 0;   // half or more are 0: really nothing there

    // sort them, smallest first (insertion sort: fine for 5 numbers)
    for (int i = 1; i < n; i++) {
      uint16_t v = vals[i];
      int j = i - 1;
      while (j >= 0 && vals[j] > v) { vals[j + 1] = vals[j]; j--; }
      vals[j + 1] = v;
    }
    return vals[n / 2];   // the middle one
  }
};
TofFilter leftFilter, frontFilter, rightFilter;

// One distance in mm, or 0 if the sensor is missing, timed out, or sees nothing in range.
uint16_t readMm(VL53L0X& sensor, bool ok) {
  if (!ok) return 0;
  uint16_t mm = sensor.readRangeSingleMillimeters();
  if (sensor.timeoutOccurred() || mm > MAX_MM) return 0;
  return mm;
}

// ---- Vives ----
Vive510 viveLeft(VIVE_LEFT_PIN), viveRight(VIVE_RIGHT_PIN);
VivePacket vivePacket = {};   // the last one sent (also printed by loop())

// One Vive -> raw x, y, or 0, 0 if it sees no light. No light: re-sync (waits ~50 ms; only this task waits,
// the ToF loop keeps running).
void readVive(Vive510& vive, uint16_t& x, uint16_t& y) {
  bool fresh = micros() - vive.lastSweepUs() < VIVE_STALE_MS * 1000;
  if (vive.status() == VIVE_RECEIVING && fresh) {
    x = vive.xCoord();
    y = vive.yCoord();
  } else {
    x = 0;
    y = 0;
    vive.sync(5);
  }
}

// Its own task (runs alongside loop()): every VIVE_SEND_MS, read both Vives and send them to the robot.
void viveTask(void*) {
  for (;;) {
    VivePacket p = vivePacket;
    readVive(viveLeft, p.leftX, p.leftY);
    readVive(viveRight, p.rightX, p.rightY);
    p.seq++;
    vivePacket = p;
    esp_now_send(target(), (const uint8_t*)&p, sizeof(p));
    vTaskDelay(pdMS_TO_TICKS(VIVE_SEND_MS));
  }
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

  viveLeft.begin();
  viveRight.begin();
  xTaskCreate(viveTask, "vive", 4096, nullptr, 1, nullptr);   // same priority as loop(): they take turns

  findRobot();
  Serial.println("Sending distances in mm (0 = nothing seen).");
}

void loop() {
  // one sensor at a time so their IR pulses don't confuse each other
  TofPacket packet;
  packet.left  = leftFilter.add(readMm(leftSensor, leftOk));
  packet.front = frontFilter.add(readMm(frontSensor, frontOk));
  packet.right = rightFilter.add(readMm(rightSensor, rightOk));

  static unsigned long lastLook = 0;   // robot not found yet: look again every 5 s
  if (!haveRobot && millis() - lastLook > 5000) {
    lastLook = millis();
    findRobot();
  }

  esp_err_t sent = esp_now_send(target(), (const uint8_t*)&packet, sizeof(packet));

  VivePacket v = vivePacket;
  Serial.printf("L %4u  F %4u  R %4u  %s  | vive left %u,%u  right %u,%u\n", packet.left, packet.front,
                packet.right, sent == ESP_OK ? "sent" : "SEND FAILED", v.leftX, v.leftY, v.rightX, v.rightY);
  // no delay: the next round starts right away (the three readings already take ~100 ms)
}
