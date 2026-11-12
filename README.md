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

## Choosing which program to run (lab demos)
The repo holds several programs. Each one is a file with its own `setup()`/`loop()`;
they all share the modules in `drivetrain/`, `behaviors/`, etc. Only **one** program
is built at a time.

| Demo | Program name | File |
|---|---|---|
| 4.2.2 wheel speed control | `lab422` | `src/lab42/lab422.cpp` |
| 4.2.3 WiFi driving | `lab423` | `src/lab42/lab423.cpp` |
| 4.2.4 beacon detection | `lab424` | `src/lab42/lab424.cpp` |
| 4.2 EC3 face the beacon | `lab42ec3` | `src/lab42/lab42ec3.cpp` |
| Full robot | `robot` | `src/main.cpp` |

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

**Adding a new program:** create `src/lab42/<name>.cpp` with `setup()`/`loop()`, then add to `platformio.ini`:
```ini
[env:<name>]
build_src_filter = ${env.build_src_filter} +<lab42/<name>.cpp>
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

## Layout (`src/`)
| Path | Job |
|---|---|
| `main.cpp` | full robot program |
| `lab42/` | one program per lab demo (see table above), plus `recitation11.ino` (reference, never built) |
| `drivetrain/diff_drive.*` | only path to the wheels: (speed, turn) → left/right targets → PID |
| `drivetrain/hbridge.*` | SN754410 H-bridge: power −1..1 → direction pins + PWM |
| `drivetrain/encoder.*` | photointerrupter counts → wheel speed |
| `drivetrain/pid.*` | generic PID controller |
| `behaviors/face_beacon.*` | find the beacon with the turret, turn the robot to face it |
| `turret.*` | servo that aims the IR sensor |
| `beacon.*` | 25 Hz vs 662 Hz IR beacon detection |
| `web.*` | WiFi + control webpage |
| `auto.*` | autonomous state machine (final project) |

Pins and tuning values live at the top of the file that uses them.
