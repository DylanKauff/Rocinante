# Hardware & Wiring Plan

## 1. The board: M5Stamp C3 (ESP32-C3)

![M5Stamp C3 pinout](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/524/C056-B_PinMap_01.jpg)

*Source: [M5Stack Stamp C3 docs](https://docs.m5stack.com/en/core/stamp_c3)*

The header has **13 GPIOs**: 0, 1, 4, 5, 6, 7, 8, 9, 10, 18, 19, 20, 21.
GPIO 2 (RGB LED) and 3 (button) are used on the board itself.

### Pin assignments

| GPIO | Connects to | Notes |
|---|---|---|
| **4** | I2C **SCL** → Top Hat, TCA9548A | same as recitation 11 |
| **5** | I2C **SDA** → Top Hat, TCA9548A | same as recitation 11 |
| **6** | Left motor → SN754410 pin 2 (1A) | PWM |
| **7** | Left motor → SN754410 pin 7 (2A) | PWM |
| **18** | Right motor → SN754410 pin 10 (3A) | PWM |
| **19** | Right motor → SN754410 pin 15 (4A) | PWM |
| **0** | Left encoder (photointerrupter out) | interrupt |
| **1** | Right encoder (photointerrupter out) | interrupt |
| **10** | IR beacon circuit output | interrupt |
| **8** | Pan servo signal | boot pin — fine as an output |
| **9** | *spare* → front bumper switches (to GND) | boot pin — pressed during power-on = boot mode |
| 20, 21 | **do not use** | USB serial to your laptop (upload + Serial monitor) |

### SN754410 H-bridge wiring

| SN754410 pin | Connects to |
|---|---|
| 1 (1,2EN), 9 (3,4EN) | **5 V** (always enabled) |
| 2, 7 / 10, 15 | GPIO 6, 7 / 18, 19 (table above) |
| 3, 6 | left motor wires |
| 11, 14 | right motor wires |
| 16 (VCC1) | 5 V (logic) |
| 8 (VCC2) | battery (motor power) |
| 4, 5, 12, 13 | GND |

> **Why 2 pins per motor (not 3):** with EN + IN1 + IN2 for each motor we'd need 12 pins and run out.
> Tying EN high and putting PWM on IN1/IN2 saves 2 pins. Forward = PWM on 1A, 2A low; reverse = the opposite.
> **Code change needed:** `drivetrain/hbridge.cpp` must PWM the IN pins instead of EN (4 PWM channels + 1 for the servo; the C3 has 6).

### Power
- **All grounds connected together** (ESP32, H-bridge, battery, servo, sensors, Top Hat). I2C won't work without a shared ground.
- ToF sensors + multiplexer: **3.3 V** from the ESP32.
- Servo: **5 V** supply, *not* the ESP32's 3.3 V pin (current spikes can reset the board).

---

## 2. ToF distance sensors

Every VL53 sensor has the **same I2C address (0x29)**, so they go through a **TCA9548A multiplexer**:
a small board on the same two I2C wires that connects one sensor at a time. **Uses zero extra GPIOs.**

```
GPIO 4/5 (I2C) ─┬── Top Hat        (0x28)
                └── TCA9548A       (0x70)
                      ├─ ch0 ── ToF FRONT-LOW   (~1" high)
                      ├─ ch1 ── ToF FRONT-HIGH  (~3.5" high)
                      ├─ ch2 ── ToF LEFT
                      └─ ch3 ── ToF RIGHT
```

```
 top view                         side view (front →)
      ┌────[LOW][HIGH]────┐          HIGH ~3.5" ───►  walls, obstacles, robots
 [L]  │      robot        │  [R]     LOW  ~1"   ───►  all of the above + CUBES
      └───────────────────┘
```

**Cube detection:** LOW sees something but HIGH doesn't (at the same distance) → it's a 2" cube.
Both see it → wall / obstacle / robot.

### Recommended parts
- Front-high: [Pololu VL53L1X](https://www.pololu.com/product/3415) — 4 m range, 2.6–5.5 V
- Front-low + sides: [Adafruit VL53L0X](https://www.adafruit.com/product/3317) — ~1.2 m range, 3–5 V
- Multiplexer: [Adafruit TCA9548A](https://www.adafruit.com/product/2717) — 8 channels, 3/5 V

### Buying + build order
1. **TCA9548A + 1× VL53L1X** (front-high) → get I2C working alongside the Top Hat.
2. **VL53L0X front-low** → cube detection.
3. **2× VL53L0X sides** → wall following / position from walls.
4. **2 bumper limit switches** → both to GPIO 9 (wired in parallel to GND) as a last-resort stop.

---

## 3. Most reliable autonomy — the rules

1. **Never block.** ToF in continuous mode; read only when data is ready. No `delay()`.
2. **Filter everything** (`filters/`): median of the last 5 readings; an error/out-of-range reading = *unknown*, never 0.
3. **Reflex first.** Every loop, before the plan: anything < ~8 cm in front → stop/back up.
4. **Every behavior times out** and falls back to something else. Nothing waits forever.
5. **Walls are landmarks.** They never move — use side distances to know/correct where you are.
6. **Test IR interference early.** ToF sensors pulse IR ~30×/s; if the beacon receiver sees it, it can look like
   "25 Hz". Shield the receiver and tighten the 25 Hz band if needed.
7. **Stay autonomous when you can.** Autonomous = shielded from tackles and no stamina cost (R28, R31).

---

**Later — gyro:** a BNO085/BNO055 plugs onto the same I2C wires (GPIO 4/5, its own address, no multiplexer
channel needed), giving a direct heading for accurate turns and odometry. No extra pins.
