// Debug printing you can switch on/off per program. Off = the prints vanish (zero cost).
// Turn on for a program in platformio.ini:   build_flags = ${env.build_flags} -D DEBUG
#pragma once
#include <Arduino.h>

#ifdef DEBUG

/// Print one line (adds the newline for you). Works like printf: LOG("speed %.1f", s);
#define LOG(...) do { Serial.printf(__VA_ARGS__); Serial.println(); } while (0)

/// Like LOG, but at most once every `ms` milliseconds. Use inside fast loops:
/// LOG_EVERY(200, "angle %d", a);
#define LOG_EVERY(ms, ...)                                      \
  do {                                                          \
    static unsigned long _lastLog = 0;                          \
    if (millis() - _lastLog >= (ms)) {                          \
      _lastLog = millis();                                      \
      LOG(__VA_ARGS__);                                         \
    }                                                           \
  } while (0)

#else

#define LOG(...)           do {} while (0)
#define LOG_EVERY(ms, ...) do {} while (0)

#endif
