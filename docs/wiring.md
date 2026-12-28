# Wiring and pin map

Defined in `firmware/include/config.h`.

| GPIO | Signal | Connect to |
|---|---|---|
| 12 | SCK | display SCL/SCK |
| 11 | MOSI | display SDA/MOSI |
| 10 | CS | display CS (some 1.3" modules have none, see troubleshooting) |
| 9 | DC | display DC |
| 8 | RST | display RES |
| 7 | BL | display BLK |
| 4 / 5 / 6 / 15 / 16 | Up / Down / Left / Right / OK | switch to GND (internal pull-ups) |
| 48 (board v1.1) or 38 (v1.0) | Back | switch to GND |
| 17 | Buzzer | passive buzzer through an NPN transistor |
| 18 | IR TX | 1 k to NPN base; IR LED + 100 ohm from 3V3 to collector |
| 21 | IR RX | 38 kHz receiver OUT (VCC 3V3) |
| 39 / 40 / 41 | RGB R / G / B | 330 ohm each, common-cathode LED |
| 13 / 14 | I2C SDA / SCL | lab header; modules need pull-ups to 3V3 |
| 42 | Lab output | LED + 330 ohm to GND |
| 47 | Lab input | switch between 3V3 and the pin |
| 2 | Lab analog | potentiometer wiper (ends on 3V3 and GND) |
| 1 | Battery sense | optional divider, below |

## Circuit

```mermaid
flowchart LR
  ESP[ESP32-S3 DevKitC-1]
  ESP -- "SPI 12,11,10,9,8 + BL 7" --> LCD[ST7789 240x240]
  BTN[6 switches to GND] -- "4,5,6,15,16,48" --> ESP
  ESP -- 17 --> Q1[NPN] --> BZ[Buzzer]
  ESP -- 18 --> Q2[NPN] --> IRL[IR LED]
  IRR[IR receiver] -- 21 --> ESP
  ESP -- "39,40,41 via 330R" --> RGB[RGB LED]
  ESP <-- "I2C 13,14" --> I2C[Lab modules]
```

The full simulation netlist is `simulation/diagram.json`.

Avoided: strapping pins 0/3/45/46, USB 19/20, UART 43/44, flash/PSRAM 26-37, and the on-board LED pin (38 on v1.1, 48 on v1.0).
Check with `python3 tools/check_pins.py`.

## Battery (optional, advanced)
Use a protected Li-ion cell, a charger module **with protection**, and a 5 V boost converter into the 5V pin.
Never wire the cell to 3V3. Sense: cell+ -> 100 k -> GPIO1 -> 100 k -> GND, then set `BATTERY_FITTED 1`.
Do not power from USB and the boost converter at once without a diode or power-path module.

## Display module without CS (N16R8 build)
Display: GND, VCC 3V3, SCL 12, SDA 11, RES 8, DC 9, BLK 7. The 7-pin module has no CS, so GPIO10 stays free.
