// Top Hat test, built ALONE: recitation 11 code (send packet count, read health every 500 ms).
// Changes from recitation 11: pins SDA 27 / SCL 14, no button or LED (27 is now SDA),
// and an I2C scan at boot so you can see if the Top Hat answers at all.
//   pio run -e labtophat -t upload -t monitor
#include <Arduino.h>
#include "Wire.h"

#define SDA_PIN 27
#define SCL_PIN 14

// by default all tophat addresses are 0x28
#define TOPHATADDRESS 0x28

uint8_t counter = 0;   // packets to report (no button, so always 0 = costs no stamina)
uint8_t health = 100;

unsigned long last_send = 0;

// Function declarations
int updateTophat();
uint8_t tophat_receive();
void tophat_send(uint8_t data);

// ADDED: list every I2C address that answers. The Top Hat should show up as 0x28.
void i2cScan() {
  Serial.print("I2C scan:");
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", a);
      found++;
    }
  }
  Serial.println(found ? "" : " nothing found (check SDA/SCL, ground, Top Hat power)");
}

void setup() {
  // initialize i2c communication (40 kHz) and serial
  Wire.begin(SDA_PIN, SCL_PIN, 40000);
  Serial.begin(115200);
  delay(500);
  i2cScan();
}

void loop() {
  // communicate with tophat (only actually talks to it every 500 ms)
  health = updateTophat();
}

// -----------------------------------------------------------------------------
// Top Hat functions (recitation 11)
// -----------------------------------------------------------------------------

// communicate with the top hat to figure out if robot is dead at a frequency of 2Hz
int updateTophat() {
  if (millis() - last_send >= 500) {
    last_send = millis();

    tophat_send(counter);        // tell tophat how many packets since last send
    counter = 0;                 // reset: we only report packets since the last send
    health = tophat_receive();   // ask tophat for current health

    Serial.print("health: ");
    Serial.print(health);
    Serial.println(health == 0 ? "  (DEAD)" : "");
  }

  return health;
}

// request health amount from tophat
uint8_t tophat_receive() {
  uint8_t n = Wire.requestFrom(TOPHATADDRESS, 1);   // ask for 1 byte
  if (n > 0 && Wire.available()) {
    return Wire.read();
  }
  Serial.println("tophat: no reply to read");
  return health;                 // keep last known value if read failed
}

// send the amount of packets/counters taken since last send
void tophat_send(uint8_t data) {
  Wire.beginTransmission(TOPHATADDRESS);
  Wire.write(data);
  uint8_t err = Wire.endTransmission();   // this is what actually puts bytes on the bus

  Serial.print("sent ");
  Serial.print(data);
  if (err != 0) {
    Serial.print("  (I2C error ");
    Serial.print(err);
    Serial.print(")");
  }
  Serial.print("  |  ");
}
