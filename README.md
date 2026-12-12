# ROCINANTE
[![Build](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml/badge.svg)](https://github.com/DylanKauff/Rocinante/actions/workflows/build.yml)

Repository built to win the MEAM 5100 competition.
Named after Don Quixote's scrappy, battle-worn horse.

ESP32-WROOM-32E DevKitC (robot) + M5Stamp C3 (ESP32-C3: ToF sensors + Vives), PlatformIO (Arduino framework). Wiring: [docs/hardware.md](docs/hardware.md).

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
| `c3` | `srcC3/` the ToF + Vive sender | M5Stamp C3 |

Test programs (each has instructions at the top of its file in `testsS2/`):

| env | checks | board |
|---|---|---|
| `s2_motor_test` | each wheel's direction + encoder (robot on a stand!) | robot |
| `s2_arm_test` | arm angles, with the robot's real settings | robot |
| `s2_servo_test` | claw + arm servos, numbers set inside the test | robot |
| `s2_memory_test` | memory leaks, stack | robot |
| `s2_interrupt_test` | encoder + beacon pulses all counted | robot |
| `c3_claw_test` | claw servos on the C3. **Unplug the Vives first** (same pins) | C3 |
| `s2_vive_test` | out of date: the Vives are on the C3 now | robot |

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

## Running the robot
1. Flash both boards (`-e c3`, `-e s2`) and power both.
2. **C3 serial:** prints `L .. F .. R .. sent | vive left x,y right x,y` about 10×/s, and `Found the robot` once the robot is on.
   - Wave a hand at each ToF sensor: wrong side? Swap the `XSHUT_` pins at the top of `srcC3/main.cpp`.
   - The Vives read `0,0` when they see no light (off the field, covered).
3. **Robot serial:** `vive left: .. | readings/s` should be about 50. 0 = nothing arriving from the C3: are both boards flashed with the same `shared/packets.h`?
4. Phone → WiFi **Rocinante** → open `http://192.168.4.1`. The top of the page says *connected*.

### The phone page
| Button | What it does |
|---|---|
| Arrows / W A S D | Drive while held. Any drive command ends whatever the robot is doing on its own |
| Claw, Arm up / score / down | Move the claw and arm |
| Refresh | Update the readings and the robot on the map (nothing updates by itself: every message costs stamina) |
| Autonomous | Follow the wall on the robot's **right** |
| Go to x, y | Drive to a Vive coordinate, around obstacles |
| Team | RED / BLUE: which goals the Score buttons use |
| Score low goal | Go to A, then B, into the wall, arm to score, claw half open |
| Score high goal | Wall follow up the ramp, turn left, arm down, drive in, open the claw |
| Auto score | Pick up the cube at A, then score the low goal |
| Face beacon | Turn left until the beacon is seen (25 or 662 Hz), then back a little |
| Spin 360 and score | Turn in place once, then score the low goal |
| Servo sweep | Swing the IR sensor servo back and forth |

**Locking the phone or leaving the page stops the robot,** including anything it's doing on its own. If the phone just drops off the WiFi, only manual driving stops (within a few seconds).

### Tuning
Almost every number is in `srcS2/main.cpp`, with a comment saying when to raise or lower it. Tune in this order, since each one builds on the one before:
1. **Wheels:** `leftPid`, `rightPid`
2. **Wall following:** `Autonomous autonomous{...}`: `wallMm` (distance to keep), `speed`, `kp` (weaves → lower, drifts away → higher), `frontStartMm` / `frontStopMm` / `cornerTurn` (corners)
3. **Go-to:** `GoTo goTo{...}`: `turnGain` (wiggles → lower), `lookaheadMm` (weaves across the line → raise)
4. **Scoring:** `Score score{...}`: the A and B points for each team, `highRedX` / `highBlueX`, `beaconBackMs`. Timings (drive in, back up, claw) are at the top of `srcS2/behaviors/score.cpp`.

**WiFi slow or crowded?** Change `ROBOT_WIFI_CHANNEL` in `shared/packets.h` (1, 6 or 11) and flash **both** boards.

## Build check (GitHub)
Every push builds the robot, the C3 and two tests on GitHub: ✅ / ❌ shows next to each commit and on the badge at the top.

## Code style
VS Code formats the lines you change on save, using `.clang-format`. Files also auto-save.

## Layout: two boards, one repo
```
srcS2/                the ROBOT (ESP32-WROOM-32E)   pio run -e s2 -t upload -t monitor
├── main.cpp          ALL pins + tuning numbers, setup(), loop()
├── actuators/        things that move
│   ├── drive         Motor, Encoder, Pid, DiffDrive (only path to the wheels)
│   ├── servo         ServoMotor (any servo), ServoSweep (swings it back and forth)
│   ├── claw          Claw (open / half / closed)
│   └── arm           Arm (up / score / down)
├── sensors/          things that measure
│   ├── beacon        Beacon (25 / 662 Hz), EdgeCounter (hardware pulse counter it reads)
│   ├── vive          Vive (filtered x, y, from the C3's readings)
│   └── c3_link       TofLink (ToF + Vive messages from the C3, over ESP-NOW)
├── location/         where am I on the field?
│   ├── pose          Pose (both Vives -> x, y, heading)
│   └── field_map     FieldMap (zones, goals, walls in Vive units)
├── behaviors/        what the robot does on its own
│   ├── wall_follow   Autonomous (right-wall following)
│   ├── go_to         GoTo (drive to a Vive coordinate, around obstacles)
│   └── score         Score (low / high goal, auto score, beacon turns)
└── comms/            talking to the outside
    ├── web           WebControl (WiFi + WebSocket commands)
    ├── web_page.h    the phone page (HTML, CSS, JavaScript)
    └── tophat        TopHat (packets + health)
srcC3/main.cpp        the small board (ESP32-C3): 3x ToF + both Vives -> ESP-NOW   pio run -e c3 -t upload -t monitor
shared/packets.h      what both boards must agree on: messages, WiFi name + channel (changed it? flash BOTH)
lib/vive510/          course Vive library (with our fixes, marked EDITED)
testsS2/              test programs, one folder each (the command is above each env in platformio.ini)
docs/                 wiring, rules, field map
```

**Settings are named** in `main.cpp`; hover a name in VS Code to see what it means:
```cpp
Motor   leftMotor{.in1 = 25, .in2 = 26, .pwmHz = 1000};
ServoSweep sweep{.servo = irServo, .startDeg = 270, .endDeg = 50, .degPerS = 240};
```
List them in the same order as the struct in the `.h` (out of order = compile error). Results are plain fields too: `beacon.freq`, `vive.x`, `tophat.health`, `sweep.on`.

**Every struct has the same shape:** settings, `begin()` once in `setup()`, `update()` every `loop()` (never waits; uses `millis()`).

**Adding something:** one feature = one `name.h` + `name.cpp` pair in the `srcS2/` folder that fits what it does. Include files from other folders with the folder name: `#include "actuators/drive.h"`. Create it in `main.cpp` with its settings, call its `begin()` and `update()`.

## Hardware + rules
- Wiring and pin maps for both boards: [docs/hardware.md](docs/hardware.md)
- Game rules + final project grading: [docs/rules.md](docs/rules.md)
- Field map dimensions (inches + mm, Marks, where each shape ends up): [docs/field_map.md](docs/field_map.md) (drawing embedded)
