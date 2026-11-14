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

Several boards plugged in? Add `upload_port = COM5` (your port, from Device Manager → *Ports*) under `[env]` in `platformio.ini`.

## Choosing which program to run (lab demos)
The repo holds several programs. Each one is a file with its own `setup()`/`loop()`;
they all share the modules in `drivetrain/`, `behaviors/`, etc. Only **one** program
is built at a time.

| Demo | Program name | File |
|---|---|---|
| 4.2.2 wheel speed control | `lab422` | `src/lab422.cpp` |
| 4.2.3 WiFi driving | `lab423` | `src/lab423.cpp` |
| 4.2.4 beacon detection | `lab424` | `src/lab424.cpp` |
| 4.2 EC3 face the beacon | `lab42ec3` | `src/lab42ec3.cpp` |
| Full robot | `robot` | `src/main.cpp` |
| ItsyBitsy beacon node (2nd board) | `beacon_node` | `src/beacon_node/` |

**Option A — buttons:** open `platformio.ini`, change this line to the program you want, save,
then use **✓ / →** as usual:
```ini
[platformio]
default_envs = lab423
```

**Option B — terminal** (no file edits):
```
pio run -e lab423 -t upload
```

**Adding a new program:** create `src/lab<name>.cpp` (**name must start with `lab`**) with `setup()`/`loop()`, then add to `platformio.ini`:
```ini
[env:lab<name>]
build_src_filter = ${env.build_src_filter} +<lab<name>.cpp>
```

## Compiling from the terminal
Open a PlatformIO terminal (VS Code bottom toolbar → terminal icon, or Ctrl+Shift+P → *PlatformIO: New Terminal*), then:
```
pio run                     # compile the default program
pio run -e lab424           # compile a specific program
pio run -e lab424 -t upload # compile + flash a specific program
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
Turn it **on** for a program in `platformio.ini` (off by default → the prints vanish, zero cost):
```ini
[env:lab423]
build_flags = ${env.build_flags} -D DEBUG
```

## Build check (GitHub)
Every push builds all programs on GitHub: ✅ / ❌ shows next to each commit and on the badge at the top.
Adding a new program? Also add its name to the list in `.github/workflows/build.yml`.

## Code style
VS Code formats the lines you change on save, using `.clang-format`. Files also auto-save.

## Layout (`src/`)
```
src/
├── main.cpp          full robot program
├── lab42*.cpp        lab demo programs (table above)
├── recitation11.ino  Top Hat reference code (never built)
├── drivetrain/       makes the wheels move
├── sensors/          reads the world
├── beacon_node/      ItsyBitsy 32u4 program (IR beacon + servo) — a separate board
├── comms/            talks to the outside world (phone, I2C bus, later the Top Hat)
├── behaviors/        "do one task" algorithms + the autonomous match plan
└── filters/          smoothing / cleaning sensor data (empty for now)
```

| Path | Job |
|---|---|
| `debug_log.h` | `LOG` / `LOG_EVERY` debug prints, on/off per program |
| `drivetrain/diff_drive.*` | only path to the wheels: (speed, turn) → left/right targets → PID |
| `drivetrain/hbridge.*` | SN754410 H-bridge: power −1..1 → direction pins + PWM |
| `drivetrain/encoder.*` | photointerrupter counts → wheel speed |
| `drivetrain/pid.*` | generic PID controller |
| `sensors/beacon.*` | beacon frequency (25 / 662 / 0), read from the beacon node over I2C |
| `sensors/ir_pan.*` | pan servo angle → pulse, sent to the beacon node over I2C |
| `comms/web.*` | WiFi + control webpage |
| `comms/i2c_bus.*` | starts the shared I2C bus (GPIO 21/22) once |
| `beacon_node/beacon_protocol.h` | I2C address + message format, shared by both boards |
| `behaviors/face_beacon.*` | find the beacon with the pan servo, turn the robot to face it |
| `behaviors/autonomous.*` | autonomous match state machine (final project) |

**Conventions**
- Include any header by its path from `src/`: `#include "sensors/beacon.h"` (set by `build_flags = -I src`).
- Function names start with their file's name: `hbridgeSet()`, `irPanSetAngle()`, `diffDriveSet()`.
- Pins and tuning values live at the top of the file that uses them.

## Hardware
Wiring, pin map, sensor plan: [docs/hardware.md](docs/hardware.md)
