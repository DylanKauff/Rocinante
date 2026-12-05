// Tiny test helpers shared by the S2 tests: check() prints PASS/FAIL, summary() prints the totals,
// checkPin() says whether a GPIO number is usable on THIS chip.
#pragma once
#include <Arduino.h>
#include "driver/gpio.h"

inline int passed = 0, failed = 0;

// One result line: "PASS  name  details" or "FAIL  name  details".
inline void check(bool ok, const char* name, const char* details = "") {
  Serial.printf("%s  %-28s %s\n", ok ? "PASS" : "FAIL", name, details);
  ok ? passed++ : failed++;
}

inline void summary() {
  Serial.printf("\n==== %d passed, %d failed ====\n", passed, failed);
  Serial.println(failed == 0 ? "ALL GOOD" : "SOMETHING FAILED: read the FAIL lines above");
}

// Is `pin` a real GPIO on this chip that we can use? Prints a PASS/FAIL line, returns the answer.
// needsOutput: the pin drives something (motor, servo), not just reads.
inline bool checkPin(const char* name, int pin, bool needsOutput) {
  char details[80];
  bool ok = needsOutput ? GPIO_IS_VALID_OUTPUT_GPIO(pin) : GPIO_IS_VALID_GPIO(pin);
  const char* why = ok ? "" : "not a GPIO on this chip";
#if CONFIG_IDF_TARGET_ESP32S2
  if (ok && pin >= 26 && pin <= 32) { ok = false; why = "used by the flash/PSRAM chip"; }
  if (ok && (pin == 0 || pin == 45 || pin == 46)) why = "(warning: boot pin, can stop the board starting)";
  if (ok && (pin == 19 || pin == 20)) why = "(warning: native USB pin, only free if you use the other USB port)";
#endif
  snprintf(details, sizeof(details), "GPIO %d %s", pin, why);
  check(ok, name, details);
  return ok;
}
