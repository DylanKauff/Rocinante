// MEMORY TEST (S2): runs your REAL robot program and watches memory for leaks.
// Run:  pio run -e s2_memory_test -t upload -t monitor
//
// Robot on blocks. While it runs, connect your phone to the robot's WiFi and USE THE PAGE A LOT
// (drive, servo button, Refresh): every request builds Strings, the most likely place for a leak.
//
// What it checks:
//   1. every pin in main.cpp exists on the S2
//   2. web.status() 20000 times: memory after = memory before (its Strings get freed)
//   3. SOAK_S seconds of the real loop(), printing memory every REPORT_S:
//      leak = free heap keeps going down; also heap not corrupted, loop() stack not nearly full
//
// Words:  heap  = memory handed out while running (String, new, WiFi buffers).
//         leak  = something takes heap and never gives it back -> after minutes/hours: crash.
//         stack = memory for local variables inside functions; too deep/too big -> crash.
#include <Arduino.h>
#include "esp_heap_caps.h"
#include "actuators/drive.h"
#include "actuators/servo.h"
#include "sensors/beacon.h"
#include "sensors/vive.h"
#include "location/pose.h"
#include "location/field_map.h"
#include "comms/tophat.h"
#include "comms/web.h"

// Pull in the real main.cpp, with its setup()/loop() renamed so this file can have its own.
#define setup robot_setup
#define loop robot_loop
#include "../../srcS2/main.cpp"
#undef setup
#undef loop

#include "check.h"
#include "robot_pins.h"

// ============================== test settings ==============================
const unsigned long SOAK_S = 300;       // how long to run the robot (s). Longer = finds slower leaks.
const unsigned long REPORT_S = 5;       // print a memory line every REPORT_S (s)
const unsigned long WARMUP_S = 20;      // WiFi grabs memory at the start; measure leaks from here (s)
const uint32_t LEAK_TOLERANCE = 2048;   // free heap may wander this much (WiFi buffers come and go)
const uint32_t MIN_HEAP_LEFT = 20000;   // lowest free heap ever must stay above this (bytes)
const uint32_t MIN_STACK_LEFT = 1024;   // loop() stack must always keep this much unused (bytes)
// ===========================================================================

unsigned long soakStart = 0, lastReport = 0;
uint32_t baseline = 0;               // free heap after warmup
bool pinsBad = false;   // a pin doesn't exist: the robot never starts
bool baselineSet = false, done = false, heapCorrupt = false;
uint32_t lowestStack = UINT32_MAX;   // least loop() stack ever left over
uint32_t loops = 0;                  // loop() runs since the last report
unsigned long longestLoopUs = 0;     // slowest single loop() since the last report

void setup() {
  Serial.begin(115200);
  delay(2000);   // time to open the serial monitor
  Serial.println("\n\n======== S2 MEMORY TEST ========");

  if (!checkRobotPins()) { summary(); pinsBad = true; return; }

  robot_setup();

  // ---- 2. web.status() builds Strings: do they all get freed? ----
  Serial.println("\n-- Strings --");
  web.status();   // first call may set something up once; not a leak
  uint32_t before = ESP.getFreeHeap();
  for (int i = 0; i < 20000; i++) {
    String s = web.status();   // s is freed at the } of each loop
  }
  uint32_t after = ESP.getFreeHeap();
  char details[80];
  snprintf(details, sizeof(details), "heap before %lu, after %lu", before, after);
  check(after + 1024 >= before, "web.status() frees its Strings", details);

  // ---- 3. soak ----
  Serial.printf("\n-- soak: real robot for %lu s (use the phone page now!) --\n", SOAK_S);
  Serial.println("  time   free heap  lowest ever  biggest block  stack left  loops/s  slowest loop");
  soakStart = lastReport = millis();
}

void loop() {
  if (pinsBad) return;
  if (done) { robot_loop(); return; }   // test over: robot keeps running normally

  // run the real robot once, timing it
  unsigned long t0 = micros();
  robot_loop();
  unsigned long took = micros() - t0;
  loops++;
  if (took > longestLoopUs) longestLoopUs = took;

  unsigned long now = millis();
  if (now - lastReport < REPORT_S * 1000) return;
  float seconds = (now - lastReport) / 1000.0;
  lastReport = now;

  // read memory
  uint32_t freeHeap = ESP.getFreeHeap();
  uint32_t lowestHeap = ESP.getMinFreeHeap();                               // lowest since power-on
  uint32_t biggest = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);    // biggest single piece
  uint32_t stackLeft = uxTaskGetStackHighWaterMark(NULL);                  // loop() stack never used (bytes)
  if (!heap_caps_check_integrity_all(true)) heapCorrupt = true;            // true = heap bookkeeping OK
  if (stackLeft < lowestStack) lowestStack = stackLeft;

  unsigned long t = (now - soakStart) / 1000;
  Serial.printf("%5lus  %9lu  %11lu  %13lu  %10lu  %7.0f  %9.1f ms\n", t, freeHeap, lowestHeap, biggest,
                stackLeft, loops / seconds, longestLoopUs / 1000.0);
  loops = 0;
  longestLoopUs = 0;

  if (!baselineSet && t >= WARMUP_S) {
    baseline = freeHeap;
    baselineSet = true;
    Serial.printf("  (baseline for leak check: %lu bytes free)\n", baseline);
  }

  if (t < SOAK_S) return;

  // ---- verdict ----
  done = true;
  Serial.println("\n-- results --");
  char details[100];
  uint32_t lost = baseline > freeHeap ? baseline - freeHeap : 0;
  snprintf(details, sizeof(details), "%lu bytes lost since warmup (allowed %lu)", lost, LEAK_TOLERANCE);
  check(lost <= LEAK_TOLERANCE, "no heap leak", details);

  snprintf(details, sizeof(details), "lowest free heap ever %lu (need > %lu)", ESP.getMinFreeHeap(), MIN_HEAP_LEFT);
  check(ESP.getMinFreeHeap() > MIN_HEAP_LEFT, "never close to out of memory", details);

  check(!heapCorrupt, "heap not corrupted", heapCorrupt ? "something wrote outside its memory" : "");

  snprintf(details, sizeof(details), "least ever left %lu bytes (need > %lu)", lowestStack, MIN_STACK_LEFT);
  check(lowestStack > MIN_STACK_LEFT, "loop() stack has room", details);

  summary();
  Serial.println("(the robot keeps running normally; reset the board to test again)");
}
