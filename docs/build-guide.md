# Build, flash, assemble, troubleshoot

## Firmware
See [flashing.md](flashing.md).

## Assembly
1. Breadboard everything first and check each menu item.
2. Measure the parts, update `enclosure/premium/pocketlab_master.scad`, export, print.
3. Solder the six switches (five-way group plus Back) to the perfboard.
4. Drop the caps into the front shell, then screw the perfboard to its four posts.
5. Seat the display in its frame (window clear), then the RGB LED, IR LED and receiver; fix with a dot of glue.
6. Glue the buzzer into its ring on the back cover.
7. Solder wires to the DevKit (trim header pins if tall), seat it on the back posts, USB towards the slot.
8. Test with USB power, add foam tape, close, fit the four M2 x 20 screws. Do not overtighten.

## Troubleshooting
| Symptom | Check |
|---|---|
| White or black screen | VCC, RES, DC, SCK, MOSI; env `hardware`, not `wokwi` |
| Module has no CS pin | many need SPI mode 3: use `tft.init(240, 240, SPI_MODE3)` in hal_esp32.cpp |
| Image rotated or shifted | change `tft.setRotation()` in hal_esp32.cpp |
| Colours inverted | add `tft.invertDisplay(false)` or `true` after init |
| Button does nothing | switch must go to GND; check the pin with the serial monitor |
| No I2C devices | 3V3, GND, SDA 13, SCL 14, pull-ups |
| IR does nothing | transistor wiring; replace the example codes in config.h with your device's codes |
| Upload fails | hold BOOT, tap RESET, release BOOT |
| Restarts on Wi-Fi scan | weak USB cable or supply |

## Hardware limits
3.3 V GPIO only. The analog reading and battery percentage are approximate. Chip temperature is internal, not room.
