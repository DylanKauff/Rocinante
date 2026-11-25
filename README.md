# ROCINANTE
[![Build](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml/badge.svg)](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml)

Repository built to win the MEAM 5100 competition.
Named after Don Quixote's scrappy, battle-worn horse.

ESP32-WROOM-32E + PlatformIO (Arduino framework). Wiring: [docs/hardware.md](docs/hardware.md).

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
1. Plug in the ESP32 (the port is found automatically).
2. Bottom toolbar: **✓** build → **→** upload → **🔌** serial monitor.

Several boards plugged in? Add `upload_port = COM5` (your port, from Device Manager → *Ports*) under `[env:robot]` in `platformio.ini`.

## Compiling from the terminal
Open a PlatformIO terminal (VS Code bottom toolbar → terminal icon, or Ctrl+Shift+P → *PlatformIO: New Terminal*), then:
```
pio run                      # compile
pio run -t upload -t monitor # compile + flash + serial monitor
pio device monitor          # serial output (Ctrl+C to quit)
pio run -t clean            # delete build files if something gets weird
```

## Debug printing
Use `LOG` instead of `Serial.printf` for debug output — it can be switched off without deleting anything:
```cpp
#include "debug_log.h"
LOG("speed %.1f", speed);               // prints one line (newline added for you)
LOG_EVERY(200, "angle %d", a);          // at most once every 200 ms — safe inside fast loops
```
Turn it **on** in `platformio.ini` (off by default → the prints vanish, zero cost):
```ini
build_flags = -I src -D DEBUG
```

## Build check (GitHub)
Every push builds the robot program on GitHub: ✅ / ❌ shows next to each commit and on the badge at the top.

## Code style
VS Code formats the lines you change on save, using `.clang-format`. Files also auto-save.

## Layout (`src/`)
```
src/
├── main.cpp          full robot program
├── drivetrain/       makes the wheels move
├── sensors/          reads the world
├── comms/            talks to the outside world (phone, Top Hat)
└── behaviors/        "do one task" algorithms + the autonomous match plan
```

| Path | Job |
|---|---|
| `debug_log.h` | `LOG` / `LOG_EVERY` debug prints, on/off with `-D DEBUG` |
| `drivetrain/diff_drive.*` | only path to the wheels: (speed, turn) → left/right targets → PID |
| `drivetrain/hbridge.*` | SN754410 H-bridge: power −1..1 → direction pins + PWM |
| `drivetrain/encoder.*` | photointerrupter counts → wheel speed |
| `drivetrain/pid.*` | generic PID controller |
| `sensors/beacon.*` | 25 Hz vs 662 Hz IR beacon detection |
| `sensors/vive.*` | Vive position (x, y): filtered wrapper around the course's `vive510.*` |
| `sensors/ir_pan.*` | servo that pans the IR sensor left/right |
| `comms/web.*` | WiFi + control webpage |
| `comms/tophat.*` | Top Hat over I2C: report WiFi packets, read health (dead = stop) |
| `behaviors/face_beacon.*` | find the beacon with the pan servo, turn the robot to face it |
| `behaviors/ir_sweep.*` | IR servo swings back and forth nonstop (on/off from the web page) |
| `behaviors/autonomous.*` | autonomous match state machine (final project) |

**Conventions**
- Include any header by its path from `src/`: `#include "sensors/beacon.h"` (set by `build_flags = -I src`).
- Function names start with their file's name: `hbridgeSet()`, `irPanSetAngle()`, `diffDriveSet()`.
- Pins and tuning values live at the top of the file that uses them.

## Hardware
Wiring, pin map, sensor plan: [docs/hardware.md](docs/hardware.md)
