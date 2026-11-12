# Rocinante
Repository built to win the MEAM 5100 competition.
Named after Don Quixote's scrappy, battle-worn horse — a humble machine that charges at every target.

ESP32-C3 + PlatformIO (Arduino framework). Current goal: Lab 4.2 mobile base.

## Setup (first time)
1. Install [VS Code](https://code.visualstudio.com/) and [Git](https://git-scm.com/).
2. In VS Code: Extensions tab → install **PlatformIO IDE** → restart VS Code.
3. Clone:
   ```
   git clone https://github.com/DylanKauff/Rocinante.git
   ```
4. VS Code → **File → Open Folder** → select the `Rocinante` folder (the one with `platformio.ini`).
   First open downloads the ESP32 toolchain (~5–10 min, watch the bottom status bar).

## Build and flash
1. Plug in the ESP32. Find its port: Windows Device Manager → *Ports (COM & LPT)*.
2. In `platformio.ini`, set `upload_port` and `monitor_port` to your port (e.g. `COM5`).
3. Bottom toolbar: **✓** build → **→** upload → **🔌** serial monitor.

## Compiling from the terminal
Open a PlatformIO terminal (VS Code bottom toolbar → terminal icon, or Ctrl+Shift+P → *PlatformIO: New Terminal*), then:
```
pio run                 # compile
pio run -t upload       # compile + flash to the ESP32
pio device monitor      # serial output (Ctrl+C to quit)
pio run -t clean        # delete build files if something gets weird
```

## Layout (`src/`)
| Path | Job |
|---|---|
| `main.cpp` | full robot program (env `robot`) |
| `lab42/lab422.cpp` | Lab 4.2.2 speed-control demo (env `lab422`) |
| `lab42/lab423.cpp` | Lab 4.2.3 WiFi driving (env `lab423`) |
| `lab42/lab424.cpp` | Lab 4.2.4 beacon detection (env `lab424`) |
| `lab42/lab42ec3.cpp` | Lab 4.2 EC3 face the beacon (env `lab42ec3`) |
| `behaviors/face_beacon.*` | reusable behavior: spin to face the beacon |
| `motion/drive.*` | only path to the motors: (speed, turn) → wheel targets → PID |
| `motion/motor.*` | H-bridge PWM + direction for both wheels |
| `motion/encoder.*` | photointerrupter counts → wheel speed |
| `motion/pid.*` | per-wheel speed control |
| `auto.*` | autonomous state machine (final project) |
| `web.*` | WiFi + control webpage |
| `beacon.*` | 25 Hz vs 662 Hz IR beacon detection |
| `recitation11.ino` | old top hat code, kept for reference (not compiled) |

Each env in `platformio.ini` builds the shared modules plus one top-level program.
Build a specific one with `pio run -e lab422` / `pio run -e robot`.
Pins and tuning values live at the top of the file that uses them.
