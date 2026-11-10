# Clank-Spank
Repository built to win the MEAM 5100 competition.

ESP32-C3 (ESP32-C3-DevKitM-1) project using PlatformIO + Arduino framework.

## Build / upload
In VS Code, use the PlatformIO toolbar at the bottom: ✓ build, → upload, 🔌 serial monitor.
Or in the terminal:

    pio run                # compile
    pio run -t upload      # compile + flash
    pio device monitor     # serial output (Ctrl+C to quit)

## Layout
- `platformio.ini` — board, port, serial speed
- `include/pins.h` — every pin number
- `src/main.cpp`   — setup() / loop(), just calls the modules
- `src/button.*`   — button press counting (debounced)
- `src/tophat.*`   — I2C top hat: send count, read health
- `lib/`           — your own reusable libraries (each in its own folder)

## Wiring
| Signal | GPIO |
|---|---|
| SDA (top hat) | 5 |
| SCL (top hat) | 4 |
| Button (to GND) | 6 |
| LED | 7 |
Top hat GND must connect to ESP32 GND.
