// Recitation 11 reference (not built): button counter + Top Hat I2C (send count, read health). Future comms/tophat.
#include "Wire.h"

// change the pins to whichever you choose
// (renamed from SDA/SCL: those names already exist in the ESP32 core)
#define SDA_PIN 21
#define SCL_PIN 22
#define BUTTON 27
#define LED 4

// by default all tophat addresses are 0x28
#define TOPHATADDRESS 0x28

uint8_t counter = 0;
uint8_t health = 100;

unsigned long last_send = 0;

// Function declarations
void updateCounter();
int updateTophat();
uint8_t tophat_recieve();
void tophat_send(uint8_t data);


void setup() {
  // setup the pins for the button and LED, pullup enabled
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);

  // initialize i2c communication (40 kHz) and serial
  Wire.begin(SDA_PIN, SCL_PIN, 40000);
  Serial.begin(115200);
}

void loop() {
  // update the button counter
  updateCounter();

  // communicate with tophat (only actually talks to it every 500 ms)
  health = updateTophat();

  // if not alive turn on external led
  if (health == 0) {
    digitalWrite(LED, HIGH);
  } else {
    digitalWrite(LED, LOW);
  }
}

// update the button press counter
void updateCounter() {
  static int previous_state = HIGH;   // button reads HIGH when not pressed (pullup)
  int current_state = digitalRead(BUTTON);
  // count on the falling edge (HIGH -> LOW = button just pressed)
  if (current_state == LOW && previous_state == HIGH) {
    counter++;
    delay(20);                         // crude debounce
  }
  previous_state = current_state;
}

// -----------------------------------------------------------------------------
// Top Hat functions
// -----------------------------------------------------------------------------

// communicate with the top hat to figure out if robot is dead at a frequency of 2Hz
// input: nothing
// return: robot health
int updateTophat() {
  if (millis() - last_send >= 500) {
    last_send = millis();

    tophat_send(counter);        // tell tophat how many presses since last send
    counter = 0;                 // reset: we only report presses since the last send
    health = tophat_receive();   // ask tophat for current health

    Serial.print("health: ");
    Serial.print(health);
    Serial.println(health == 0 ? "  (DEAD)" : "");
  }

  return health;
}

// request health amount from tophat
// input: nothing
// return: uint8_t health of robot
uint8_t tophat_receive() {
  uint8_t n = Wire.requestFrom(TOPHATADDRESS, 1);   // ask for 1 byte
  if (n > 0 && Wire.available()) {
    return Wire.read();
  }
  Serial.println("tophat: no reply to read");
  return health;                 // keep last known value if read failed
}

// send the amount of packets/counters taken since last send
// input: uint8_t number of packets or counters
// return: none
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
