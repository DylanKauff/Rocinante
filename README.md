# ROCINANTE
[![Build](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml/badge.svg)](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml)

Repository built to win the MEAM 5100 competition.
Named after Don Quixote's scrappy, battle-worn horse.

ESP32-WROOM-32E DevKitC (robot) + ESP32-C3 (ToF sensors), PlatformIO (Arduino framework). Wiring: [docs/hardware.md](docs/hardware.md).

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
Two programs, one per board. Each has an **env** (a build recipe in `platformio.ini`):

| env | builds | for the board |
|---|---|---|
| `s2` (default) | `srcS2/` the robot | ESP32-WROOM-32E DevKitC |
| `c3` | `srcC3/` the ToF sender | ESP32-C3 |
| `s2_memory_test`, `s2_interrupt_test` | `testsS2/` + the real robot code | robot board |

**Buttons:** bottom toolbar → click the env name (shows `env:s2`) to pick an env → **✓** build → **→** upload → **🔌** serial monitor.

**Terminal** (bottom toolbar terminal icon, or Ctrl+Shift+P → *PlatformIO: New Terminal*):
```
pio run                                  # build the robot (env s2)
pio run -e s2 -t upload -t monitor       # build + flash the robot + watch its serial
pio run -e c3 -t upload -t monitor       # build + flash the C3 + watch its serial
pio run -e s2_interrupt_test -t upload -t monitor   # run a test on the robot board
pio device monitor                       # serial only (Ctrl+C to quit)
pio run -t clean                         # delete build files if something gets weird
```
**Both boards plugged in?** Uploads go to whichever port PlatformIO finds first. `pio device list` shows the ports; then add under each env in `platformio.ini`:
```ini
upload_port = COM5
monitor_port = COM5
```

## Running wall follow
1. Flash the C3 (`-e c3`). Its serial prints `L .. F .. R .. sent` about 10×/s. Wave a hand at each sensor to check left/front/right are the right way round (wrong? swap the `XSHUT_` pins at the top of `srcC3/main.cpp`).
2. Flash the robot (`-e s2`), power both boards.
3. Phone → WiFi **Rocinante** → open the address the robot prints (usually `http://192.168.4.1`). Tap **Refresh**: *Walls* shows the C3's distances.
4. Put the robot near a wall on its **right**, tap **Autonomous: ON**. Any drive button, STOP, or leaving/locking the page turns it off.
5. Tune in `srcS2/main.cpp` → `Autonomous autonomous{...}`: `wallMm` (distance to keep), `speed`, `kp` (wobbles → lower, drifts away → higher), `frontStartMm`/`frontStopMm`/`cornerTurn` (corner arc). The robot's serial prints what it decided every 200 ms.

## Build check (GitHub)
Every push builds the robot program on GitHub: ✅ / ❌ shows next to each commit and on the badge at the top.

## Code style
VS Code formats the lines you change on save, using `.clang-format`. Files also auto-save.

## Layout: two boards, one repo
```
srcS2/              the ROBOT (ESP32-WROOM-32E)   pio run -e s2 -t upload -t monitor
├── main.cpp        ALL pins + tuning numbers, setup(), loop()
├── drive.h/.cpp    Motor, Encoder, Pid, DiffDrive (only path to the wheels)
├── servo.h/.cpp    ServoMotor (any servo), ServoSweep (swings it back and forth)
├── beacon.h/.cpp   Beacon (25 / 662 Hz), EdgeCounter (hardware pulse counter it reads)
├── vive.h/.cpp     Vive (filtered x, y)
├── tophat.h/.cpp   TopHat (packets + health)
├── tof_link.h/.cpp TofLink (ToF distances from the C3, over ESP-NOW)
├── web.h/.cpp      WebControl (WiFi + phone page)
├── web_page.h      the phone page HTML
└── autonomous.h/.cpp Autonomous (right-wall following)
lib/vive510/        course Vive library (don't edit)
srcC3/main.cpp      the small board (ESP32-C3): 3x VL53L0X ToF -> ESP-NOW   pio run -e c3 -t upload -t monitor
testsS2/            test programs for the robot board (each runs the real srcS2/main.cpp)
├── memory_test/    heap leaks, heap corruption, loop() stack    pio run -e s2_memory_test -t upload -t monitor
└── interrupt_test/ fakes encoder + beacon pulses, checks every one is counted
                                                                 pio run -e s2_interrupt_test -t upload -t monitor
```

**Settings are named** in `main.cpp`; hover a name in VS Code to see what it means:
```cpp
Motor   leftMotor{.in1 = 25, .in2 = 26, .pwmHz = 1000};
ServoSweep sweep{.servo = irServo, .startDeg = 270, .endDeg = 50, .degPerS = 240};
```
List them in the same order as the struct in the `.h` (out of order = compile error). Results are plain fields too: `beacon.freq`, `vive.x`, `tophat.health`, `sweep.on`.

**Every struct has the same shape:** settings, `begin()` once in `setup()`, `update()` every `loop()` (never waits; uses `millis()`).

**Adding something:** one feature = one `name.h` + `name.cpp` pair in `srcS2/`, named after its struct. Create it in `main.cpp` with its settings, call its `begin()` and `update()`.

## Hardware + rules
- Wiring and pin maps for both boards: [docs/hardware.md](docs/hardware.md)
- Game rules + final project grading: [docs/rules.md](docs/rules.md)
- Field map dimensions (inches + mm, Marks, where each shape ends up): [docs/field_map.md](docs/field_map.md) (drawing embedded)
