// ESP32-C3 program: 3x VL53L0X ToF (left, front, right) on one I2C bus.
// Nonstop (~100 ms per round): read all three, smooth each with a median of its last SAMPLES readings,
// print them, and send the smoothed values to the robot over ESP-NOW (wireless).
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
constexpr int SAMPLES = 5;          // readings per sensor for the median (odd: 3, 5, 7). 1 = no smoothing. Laggy? lower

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
  packet.left  = leftFilter.add(readMm(leftSensor, leftOk));
  packet.front = frontFilter.add(readMm(frontSensor, frontOk));
  packet.right = rightFilter.add(readMm(rightSensor, rightOk));

  esp_err_t sent = esp_now_send(BROADCAST, (const uint8_t*)&packet, sizeof(packet));

  Serial.printf("L %4u  F %4u  R %4u  %s\n", packet.left, packet.front, packet.right,
                sent == ESP_OK ? "sent" : "SEND FAILED");
  // no delay: the next round starts right away (the three readings already take ~100 ms)
}
