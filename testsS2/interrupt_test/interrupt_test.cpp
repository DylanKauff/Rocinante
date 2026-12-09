// INTERRUPT TEST (S2): fakes encoder + beacon pulses and checks your real code counts every one.
// Run:  pio run -e s2_interrupt_test -t upload -t monitor
//
// BEFORE RUNNING: unplug the SIGNAL wires of both encoders and the IR beacon circuit
// (this test drives those pins itself and would fight the sensors). Robot on blocks.
//
// How it fakes pulses with no extra wires: an ESP32 pin can be input AND output at once.
// The robot code keeps reading the pin as usual; this test also switches the output on and writes
// HIGH/LOW to it, and the input (and its interrupt) sees exactly what we wrote.
//
// What it checks:
//   1. every pin in main.cpp exists on the S2
//   2. interrupt handlers live in fast RAM (IRAM_ATTR), so WiFi/flash can't crash them
//   3. encoders: 1000 clean pulses -> exactly 1000 counts
//   4. encoder noise filter: pulses closer than minGapUs get ignored
//   5. how long one encoder interrupt takes (it pauses everything else while it runs)
//   6. encoders still count every pulse while the full robot runs (WiFi, Vive, web, PID)
//   7. beacon (hardware pulse counter): 662 Hz -> 662, 25 Hz -> 25, nothing -> 0
#include <Arduino.h>
#include "esp_timer.h"
#include "esp_memory_utils.h"
#include "driver/gpio.h"
#include "drive.h"
#include "servo.h"
#include "beacon.h"
#include "vive.h"
#include "pose.h"
#include "field_map.h"
#include "tophat.h"
#include "web.h"

// Pull in the real main.cpp, with its setup()/loop() renamed so this file can have its own.
#define setup robot_setup
#define loop robot_loop
#include "../../srcS2/main.cpp"
#undef setup
#undef loop

#include "check.h"
#include "robot_pins.h"

void m_pulseISR(void* v);   // the Vive's interrupt handler, from vive510.cpp

// ============================== fake pulses ==============================

// Turn the pin's output on too (it stays an input). Starts LOW.
void driveToo(int pin) {
  gpio_set_level((gpio_num_t)pin, 0);
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT_OUTPUT);
}

// Back to input only, so the real sensor can drive it again.
void release(int pin) {
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT);
}

// n rising edges, one every gapUs (waits here until done).
void burst(int pin, int n, int gapUs) {
  for (int i = 0; i < n; i++) {
    gpio_set_level((gpio_num_t)pin, 1);
    delayMicroseconds(gapUs / 2);
    gpio_set_level((gpio_num_t)pin, 0);
    delayMicroseconds(gapUs - gapUs / 2);
  }
}

// Pulses in the background from a timer, so loop() keeps running meanwhile.
struct BackgroundPulses {
  int pin = -1;
  bool level = false;
  volatile uint32_t rises = 0;   // rising edges made so far
  esp_timer_handle_t timer = nullptr;

  static void onTimer(void* self) {   // runs every half period: flip the pin
    BackgroundPulses* p = (BackgroundPulses*)self;
    p->level = !p->level;
    gpio_set_level((gpio_num_t)p->pin, p->level);
    if (p->level) p->rises = p->rises + 1;
  }

  void start(int pinToPulse, float hz) {
    pin = pinToPulse;
    level = false;
    rises = 0;
    esp_timer_create_args_t args = {};
    args.callback = onTimer;
    args.arg = this;
    args.name = "pulses";
    esp_timer_create(&args, &timer);
    esp_timer_start_periodic(timer, (uint64_t)(1e6 / (2 * hz)));   // flip twice per period
  }

  void stop() {
    esp_timer_stop(timer);
    esp_timer_delete(timer);
    timer = nullptr;
    gpio_set_level((gpio_num_t)pin, 0);
  }
};

// Run the real robot loop for ms milliseconds. Returns how many times loop() ran.
uint32_t runRobot(unsigned long ms) {
  uint32_t loops = 0;
  unsigned long start = millis();
  while (millis() - start < ms) {
    robot_loop();
    loops++;
  }
  return loops;
}

// ============================== the tests ==============================

char details[120];

void testIram() {
  Serial.println("\n-- interrupt handlers in fast RAM (IRAM_ATTR) --");
  check(esp_ptr_in_iram((void*)&Encoder::onEdge), "Encoder::onEdge in IRAM");
  check(esp_ptr_in_iram((void*)&m_pulseISR), "Vive m_pulseISR in IRAM");
}

// 1000 clean pulses, slow enough to pass the noise filter -> exactly 1000.
void testEncoderCounts(const char* name, Encoder& enc) {
  uint32_t before = enc.ticks;
  burst(enc.pin, 1000, 4 * enc.minGapUs);
  delay(2);
  uint32_t got = enc.ticks - before;
  snprintf(details, sizeof(details), "sent 1000, counted %lu", got);
  check(got == 1000, name, details);
}

// Pulses 5x closer than minGapUs -> most must be dropped (about 1 in 5 kept).
void testNoiseFilter(const char* name, Encoder& enc) {
  int gap = enc.minGapUs / 5;
  if (gap < 4) gap = 4;
  uint32_t before = enc.ticks;
  burst(enc.pin, 1000, gap);
  delay(2);
  uint32_t got = enc.ticks - before;
  snprintf(details, sizeof(details), "1000 pulses %d us apart, kept %lu (minGapUs %lu)", gap, got,
           enc.minGapUs);
  check(got > 0 && got < 500, name, details);
}

// Same pulses with the interrupt off, then on: the extra time is the interrupt's.
// Waits by counting (not by clock) so the interrupt's time actually shows up.
void spin(int n) {
  for (int i = 0; i < n; i++) asm volatile("nop");   // "nop" = do nothing for one tick; volatile = compiler must keep it
}
float timePulses(int pin, int n, int spinCount) {
  unsigned long t0 = micros();
  for (int i = 0; i < n; i++) {
    gpio_set_level((gpio_num_t)pin, 1);
    spin(spinCount);
    gpio_set_level((gpio_num_t)pin, 0);
    spin(spinCount);
  }
  return micros() - t0;
}
void testInterruptCost(Encoder& enc) {
  const int N = 2000, SPIN = 2000;   // SPIN: wait between edges (the gap printed below)
  gpio_intr_disable((gpio_num_t)enc.pin);
  float off = timePulses(enc.pin, N, SPIN);
  gpio_intr_enable((gpio_num_t)enc.pin);
  float on = timePulses(enc.pin, N, SPIN);
  float usEach = (on - off) / N;
  snprintf(details, sizeof(details), "%.2f us per edge (pulse gap ~%.0f us)", usEach, off / N);
  check(usEach < 10, "encoder interrupt is short", details);
}

// Both encoders pulsing from timers while the whole robot runs: every pulse counted?
void testCountsWhileRunning() {
  BackgroundPulses left, right;
  uint32_t l0 = leftEnc.ticks, r0 = rightEnc.ticks;
  left.start(leftEnc.pin, 1000);   // 1000 pulses/s
  right.start(rightEnc.pin, 700);  // different rate so a mix-up shows
  uint32_t loops = runRobot(3000);
  left.stop();
  right.stop();
  delay(2);
  uint32_t gotL = leftEnc.ticks - l0, gotR = rightEnc.ticks - r0;
  snprintf(details, sizeof(details), "sent %lu, counted %lu", (uint32_t)left.rises, gotL);
  check(gotL == left.rises, "left encoder, robot running", details);
  snprintf(details, sizeof(details), "sent %lu, counted %lu", (uint32_t)right.rises, gotR);
  check(gotR == right.rises, "right encoder, robot running", details);
  snprintf(details, sizeof(details), "%lu loops in 3 s", loops);
  check(loops > 0, "loop() kept running", details);
}

// Beacon pin pulsed at hz for 2 s while the robot runs -> beacon.freq should read `expect`.
void testBeacon(float hz, int expect) {
  BackgroundPulses pulses;
  if (hz > 0) pulses.start(beacon.pin, hz);
  runRobot(2000);
  if (hz > 0) pulses.stop();
  char name[40];
  snprintf(name, sizeof(name), "beacon %g Hz -> %d", hz, expect);
  snprintf(details, sizeof(details), "beacon.freq = %d", beacon.freq);
  check(beacon.freq == expect, name, details);
}

// ============================== setup / loop ==============================

void setup() {
  Serial.begin(115200);
  delay(2000);   // time to open the serial monitor
  Serial.println("\n\n======== S2 INTERRUPT TEST ========");
  Serial.println("Encoder + beacon SIGNAL wires unplugged? Starting in 3 s...");
  delay(3000);

  if (!checkRobotPins()) { summary(); return; }

  robot_setup();   // the real setup: interrupts attached exactly like on the robot
  testIram();

  driveToo(leftEnc.pin);
  driveToo(rightEnc.pin);
  driveToo(beacon.pin);

  Serial.println("\n-- encoders --");
  testEncoderCounts("left encoder 1000 pulses", leftEnc);
  testEncoderCounts("right encoder 1000 pulses", rightEnc);
  testNoiseFilter("left encoder noise filter", leftEnc);
  testNoiseFilter("right encoder noise filter", rightEnc);
  testInterruptCost(leftEnc);

  Serial.println("\n-- encoders while the robot runs (3 s) --");
  testCountsWhileRunning();

  Serial.println("\n-- beacon (2 s each) --");
  testBeacon(662, 662);
  testBeacon(25, 25);
  testBeacon(0, 0);

  release(leftEnc.pin);
  release(rightEnc.pin);
  release(beacon.pin);
  summary();
  Serial.println("(reset the board to test again)");
}

void loop() {}
