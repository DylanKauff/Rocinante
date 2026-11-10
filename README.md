# Clank-Spank
Repository built to win the MEAM 5100 competition.

ESP32-C3 + PlatformIO (Arduino framework). Current goal: Lab 4.2 mobile base.

## Build / upload
VS Code PlatformIO toolbar (bottom): ✓ build, → upload, 🔌 serial monitor. Or:

    pio run                # compile
    pio run -t upload      # compile + flash
    pio device monitor     # serial output

## Layout (`src/`)
| File | Job |
|---|---|
| `main.cpp` | setup()/loop(), ties modules together |
| `motor.*` | H-bridge PWM + direction for both wheels |
| `encoder.*` | photointerrupter counts → wheel speed |
| `pid.*` | per-wheel speed control |
| `web.*` | WiFi + control webpage |
| `beacon.*` | 25 Hz vs 662 Hz IR beacon detection |
| `recitation11.ino` | old top hat code, kept for reference (not compiled) |

Pins and tuning values live at the top of the file that uses them.
