# Premium case (phase 1)
Layout reference: Ravindra JOB, https://github.com/ravindrajob/impression_3d (project 61), CC BY-SA 4.0
(https://creativecommons.org/licenses/by-sa/4.0/). Changed: new geometry, size, parts and colours.
This premium case design is shared under CC BY-SA 4.0.

**NOT print-ready.** Board, display, switch, buzzer, IR and USB sizes are placeholders ([MEASURE]).

- Viewer: `prototype/case_viewer.html`. The website simulator shows the same meshes. Source: `pocketlab_master.scad`.
- Size 112 x 66 x 27 mm. Hardware: 4 x M2 x 20 countersunk screws (front to rear).
- Print: front shell face down, rear shell back down, keys flange down. Bezel in turquoise, OK key in orange.

## Audit of the old case
96 x 52 x 27 mm, screws from the back, no Back key, no seam lip on the front/rear split line. Old files are kept in `enclosure/`.

## Component verification
| Part | CAD | Firmware | Still to measure |
|---|---|---|---|
| DevKitC-1-N16R8 | 62.74 x 25.4 | 16 MB flash, octal PSRAM set; GPIO35-37 unused | USB positions and height, headers, antenna overhang |
| 1.3" ST7789 7-pin | 39.22 x 27.78 x 3.2, turned sideways | no CS, SPI mode 3, rotation 1 | thickness, visible-area offset, pin end |
| 6 tact switches | 6 x 6, 5 high | Back = GPIO48 (v1.1) or 38 (v1.0) | actuator height |
| Buzzer | 12 dia, seat added | GPIO17 via transistor | height |
| IR LED, receiver, RGB LED | 5 mm collars, receiver ledge | GPIO18, 21, 39-41 | receiver body size |

The display is held by a locating frame only: fix it with thin foam tape. Battery is disabled (build stops if enabled).
The perfboard sits over the ESP32 antenna end, so Wi-Fi range may drop; check on hardware.

## Test report
- PASS: host UI test, 85 checks (includes Back).
- PASS: check_pins.py, 24 pins, no conflicts.
- PASS: 5 STLs exported with OpenSCAD 2021.01, each watertight.
- PASS: no overlap above 1 mm3 between case, keys, bezel and placeholder parts (screws excluded; part-to-part not checked).
- PASS: prototype and case viewer load in headless desktop Chromium, no page errors.
- The website simulator uses its own brand colours (`tools/viewer_to_meshes.py`); geometry is identical.
- NOT TESTED: ESP32 firmware compile (PlatformIO packages unavailable here), Wokwi run, Android, slicing.
- REQUIRES REAL HARDWARE: fit, display orientation, USB plugs, key travel, IR, Wi-Fi range.

**NOT print-ready.**
