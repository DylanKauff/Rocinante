# Hardware & Wiring Plan

## 1. The board: ESP32-WROOM-32E (ESP32-DevKitC style)

![ESP32-DevKitC pin layout](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/_images/esp32_devkitC_v4_pinlayout.png)

*Source: [Espressif ESP32-DevKitC user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html).
Pin numbers below are **GPIO numbers** — match them to the labels printed on your board (header positions vary between board brands).*

### Pins to avoid

| GPIO | Why |
|---|---|
| 6, 7, 8, 9, 10, 11 | **never** — wired to the flash chip |
| 1, 3 | USB serial to your laptop (upload + Serial monitor) |
| 0, 2, 5, 12, 15 | boot pins — can stop the board from starting (12 is the worst) |
| 34, 35, 36, 39 | **input only**, no internal pull-up |
| 36, 39 | known glitch: false pulses → don't use for interrupts |

### Pin assignments

| GPIO | Connects to | Notes |
|---|---|---|
| **21** | I2C **SDA** → Top Hat, TCA9548A, beacon node | ESP32 default I2C |
| **22** | I2C **SCL** → Top Hat, TCA9548A, beacon node | ESP32 default I2C |
| **25** | Left motor → SN754410 pin 2 (1A) | PWM |
| **26** | Left motor → SN754410 pin 7 (2A) | PWM |
| **32** | Right motor → SN754410 pin 10 (3A) | PWM |
| **33** | Right motor → SN754410 pin 15 (4A) | PWM |
| **34** | Left encoder (photointerrupter out) | interrupt, input only* |
| **35** | Right encoder (photointerrupter out) | interrupt, input only* |
| **13** | Front bumper switches (to GND) | input with pull-up |
| *spare* | 4, 14, 16, 17, 18, 19, 23, 27 | free for later (14 pulses briefly at boot) |

The **IR beacon and pan servo** are on the ItsyBitsy beacon node (section 2), reached over I2C.

\* 34/35 have no internal pull-up. If your photointerrupter output is open-collector, add a **10 kΩ resistor to 3.3 V**.

### SN754410 H-bridge wiring (2 pins per motor)

| SN754410 pin | Connects to |
|---|---|
| 1 (1,2EN), 9 (3,4EN) | **5 V** (always enabled) |
| 2, 7 / 10, 15 | GPIO 25, 26 / 32, 33 (table above) |
| 3, 6 | left motor wires |
| 11, 14 | right motor wires |
| 16 (VCC1) | 5 V (logic) |
| 8 (VCC2) | battery (motor power) |
| 4, 5, 12, 13 | GND |

### Power
- **All grounds connected together** (ESP32, ItsyBitsy, H-bridge, battery, servo, sensors, Top Hat). I2C won't work without a shared ground.
- ToF sensors + multiplexer: **3.3 V** (3V3 pin).
- Servo: **5 V** supply (5V pin or battery regulator), *not* 3.3 V (current spikes can reset the board).

---

## 2. Beacon node: ItsyBitsy 32u4

A second small board that does the timing-critical beacon work so the ESP32 doesn't have to:
it **measures the IR beacon frequency** and **drives the pan servo**. The ESP32 talks to it over I2C
(address **0x30**) — asks "what frequency?" and sends "move the servo".
Program it with `pio run -e beacon_node -t upload` (code: `src/beacon_node/`).

| ItsyBitsy pin | Connects to | Notes |
|---|---|---|
| **2 (SDA)** | ESP32 GPIO 21 | I2C data |
| **3 (SCL)** | ESP32 GPIO 22 | I2C clock |
| **7** | IR beacon circuit output | interrupt (INT6) |
| **9** | Pan servo signal | servo power from 5 V, not the ItsyBitsy |
| **G** | common ground | **must** share ground with the ESP32 |
| **USB / BAT** | power | USB while testing; 5 V into **BAT** on the robot |

> ⚠️ **Use the 3 V ItsyBitsy 32u4** (8 MHz) — it talks 3.3 V like the ESP32.
> The **5 V** version needs a **level shifter** on SDA/SCL (e.g. [Adafruit BSS138, #757](https://www.adafruit.com/product/757))
> and `board = itsybitsy32u4_5V` in `platformio.ini`; connecting it straight to the ESP32 can damage the ESP32.
>
> **I2C pull-ups:** the bus needs one pair of pull-up resistors to **3.3 V** (most breakouts, e.g. the TCA9548A, already have them).
> If nothing on the bus has them, add 4.7 kΩ from SDA and SCL to 3.3 V. The beacon node turns its own internal pull-ups off.

---

## 3. ToF distance sensors

Every VL53 sensor has the **same I2C address (0x29)**, so they go through a **TCA9548A multiplexer**:
a small board on the same two I2C wires that connects one sensor at a time. **Uses zero extra GPIOs.**

```
GPIO 21/22 (I2C) ─┬── Top Hat        (0x28)
                  ├── Beacon node    (0x30)   ItsyBitsy 32u4: IR beacon + pan servo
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
4. **2 bumper limit switches** → both to GPIO 13 (wired in parallel to GND) as a last-resort stop.

---

## 4. Adding more sensors

| Adding… | Plugs into | Uses a GPIO? |
|---|---|---|
| Another ToF | next free multiplexer channel (ch4–ch7) | no |
| Gyro / IMU (e.g. BNO085, BNO055) | I2C wires directly (GPIO 21/22), its own address | no |
| Any other I2C sensor | I2C wires directly, or a mux channel if its address clashes | no |
| A switch / digital sensor | a spare GPIO (4, 16, 17, 18, 19, 23, 27) | yes |
| An analog sensor | GPIO 32–39 only (ADC1 — the other ADC doesn't work while WiFi is on) | yes |
