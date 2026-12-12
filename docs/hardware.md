# Hardware & Wiring Plan

Two boards: the **robot** (ESP32-WROOM-32E DevKitC, section 1) and the **ToF board** (ESP32-C3, section 2).
They talk wirelessly over ESP-NOW: no data wires between them.

## 1. The board: ESP32-WROOM-32E (ESP32-DevKitC style)

![ESP32-DevKitC pin layout](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/_images/esp32_devkitC_v4_pinlayout.png)

*Source: [Espressif ESP32-DevKitC user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html).
Pin numbers below are **GPIO numbers** — match them to the labels printed on your board (header positions vary between board brands).*

### Pins to avoid

| GPIO | Why |
|---|---|
| 6, 7, 8, 9, 10, 11 | **never** — wired to the flash chip |
| 1, 3 | UART0 (GPIO 1 TX, GPIO 3 RX), shared with USB serial; now connected to the camera |
| 0, 2, 5, 12, 15 | boot pins — can stop the board from starting (12 is the worst) |
| 34, 35, 36, 39 | **input only**, no internal pull-up |
| 36, 39 | known glitch: false pulses → don't use for interrupts |

### Pin assignments

| GPIO | Connects to | Notes |
|---|---|---|
| **27** | I2C **SDA** → Top Hat | |
| **14** | I2C **SCL** → Top Hat | pulses briefly at boot (harmless for I2C) |
| **25** | Left motor → SN754410 pin 2 (1A) | PWM |
| **26** | Left motor → SN754410 pin 7 (2A) | PWM |
| **32** | Right motor → SN754410 pin 10 (3A) | PWM |
| **33** | Right motor → SN754410 pin 15 (4A) | PWM |
| **34** | Left encoder (photointerrupter out) | interrupt, input only* |
| **35** | Right encoder (photointerrupter out) | interrupt, input only* |
| **19** | IR beacon circuit output | interrupt |
| **4** | IR servo signal | PWM |
| **13** | Front bumper switches (to GND) | input with pull-up |
| 22, 23 | free (the Vives moved to the C3) | |
| **16** | Claw RIGHT servo signal | PWM |
| **17** | Arm servo signal (swings the claw: up / score / down) | PWM |
| **21** | Claw LEFT servo signal | PWM |
| **1 (TX), 3 (RX)** | Camera UART | Shared with USB serial; disconnect the camera if it interferes with upload or the Serial monitor |
| *spare* | none left (input-only 36, 39 are free for sensors) | |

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
- **All grounds connected together** (ESP32, H-bridge, battery, servo, sensors, Top Hat). I2C won't work without a shared ground.
- Servo: **5 V** supply (5V pin or battery regulator), *not* 3.3 V (current spikes can reset the board).

---

## 2. Small board: ESP32-C3 + 3x VL53L0X + 2x Vive

Code: `srcC3/main.cpp` (env `c3`). Reads the three sensors one at a time, ~10x/s, and both Vives 50x/s, and sends
them to the robot over ESP-NOW. The messages and the WiFi channel (same as the robot's web network) are in `shared/packets.h`. The robot receives them in `srcS2/sensors/c3_link.cpp`.

```
 top view
          [FRONT]  (slightly right of center)
      ┌──────────────────┐
 [LEFT]│      robot      │[RIGHT]   wall following keeps the wall on the RIGHT
      └──────────────────┘
```

### C3 pin assignments

| C3 GPIO | Connects to | Notes |
|---|---|---|
| **6** | I2C **SDA** → all 3 ToF sensors | shared bus |
| **7** | I2C **SCL** → all 3 ToF sensors | shared bus |
| **8** | **FRONT** ToF XSHUT | strapping pin: fine here, the sensor's pull-up holds it high at boot |
| **4** | **LEFT** ToF XSHUT | |
| **10** | **RIGHT** ToF XSHUT | |
| **0** | Vive LEFT (back-left corner) photodiode circuit output | interrupt |
| **1** | Vive RIGHT (back-right corner) photodiode circuit output | interrupt |
| 3V3 | VIN of all 3 sensors | |
| GND | GND of all 3 sensors | |

Front (XSHUT 8) checked on the robot; left (XSHUT 4) and right (XSHUT 10) are what the code assumes. Check with the C3's serial
(wave a hand at each sensor); wrong side → swap the `XSHUT_` numbers at the top of `srcC3/main.cpp`.

**Why XSHUT:** every VL53L0X starts at the **same I2C address (0x29)**. At startup the C3 holds all of them off, then turns
them on one at a time and gives each its own address: left 0x30, front 0x31, right 0x32. A sensor that doesn't answer is
skipped and always reads 0.

### C3 pins to avoid

| C3 GPIO | Why |
|---|---|
| 2, 8, 9 | boot (strapping) pins: nothing that pulls them LOW at power-up (9 = BOOT button) |
| 11–17 | flash chip on most C3 boards |
| 18, 19 | native USB (upload + serial) |
| 20, 21 | UART0 |
| *spare* | 3, 5 |

### Power
- Sensors run on the C3's **3.3 V**. The C3 itself needs power (USB, or 5 V into its 5V pin from the robot's supply).
- ESP-NOW is wireless, so the boards don't need a data wire. If they share a supply, they share its ground.

---

## 3. Adding more sensors

| Adding… | Plugs into | Uses a GPIO? |
|---|---|---|
| Another ToF | C3 I2C bus (GPIO 6/7) + a spare C3 GPIO for its XSHUT, new address 0x33 | yes, on the C3 |
| Gyro / IMU (e.g. BNO085, BNO055) | robot I2C wires (GPIO 27/14), its own address | no |
| Any other I2C sensor | robot I2C wires, its own address | no |
| A switch / digital sensor | robot GPIO 36 or 39 (input only, no pull-up) | yes |
| An analog sensor | GPIO 32–39 only (ADC1 — the other ADC doesn't work while WiFi is on) | yes |
