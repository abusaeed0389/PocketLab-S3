# User guide

## Device
Up/Down choose, OK opens, Back (or Left) returns, hold OK for the dashboard.
- **Wi-Fi Info:** OK scans, Up/Down scroll.
- **Bluetooth:** OK toggles visibility, Right scans, the screen shows the 6-digit app PIN (new on every start).

## Website or app
1. **USB** (desktop Chrome/Edge): Connect > Connect by USB. No PIN.
2. **Bluetooth** (Chrome, or the Android app): Connect > pick PocketLab-S3 > enter the PIN.
3. Open a tool. Every result comes from the device; nothing is filled in without one.

The language button switches between English and Bangla.

## Lab wiring for tools
| Tool | Wiring |
|---|---|
| GPIO | LED + 330 ohm on GPIO42, switch 3V3 to GPIO47, pot wiper on GPIO2 |
| SPI loopback | jumper GPIO42 to GPIO47 (remove LED and switch) |
| UART monitor | other device TX to GPIO47, RX to GPIO42, common GND, 3.3 V logic only |
| I2C | SDA 13, SCL 14 |

## Test on real hardware
| Check | Expected |
|---|---|
| Self-test | all Pass, one beep |
| Wi-Fi scan | your router appears with the right channel |
| BLE scan | a known BLE device or beacon appears |
| Bluetooth connect | wrong PIN refused, right PIN unlocks |
| GPIO | LED follows HIGH/LOW and PWM |
| SPI loopback | 8 of 8 with the jumper, fewer without |

## Troubleshooting
| Symptom | Check |
|---|---|
| App finds nothing | device Visible ON; phone Bluetooth on; Location on for Android 11 or older |
| USB connect times out | UART port, data cable, close other serial programs |
| No Wi-Fi results | the radio is 2.4 GHz only |
