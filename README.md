# PocketLab S3

<img src="branding/logo.svg" width="96" alt="PocketLab S3 logo">

An ESP32-S3 pocket electronics lab: firmware, website, Android app and a 3D case.
The website and app are available in English and Bangla.

![3D render](docs/preview.png)

> **Status: prototype.** Not verified on real hardware. The APK and firmware are built by GitHub Actions.
> The 3D case is **not print-ready**: measure your parts first.

## What it does
| Tool | Hardware needed |
|---|---|
| Passive Wi-Fi scan (SSID, BSSID, channel, RSSI, security) | built in, 2.4 GHz only |
| BLE scan and visibility (no Bluetooth Classic) | built in |
| GPIO output, PWM, input, analog, button monitor | LED, switch, potentiometer |
| I2C scan, SPI loopback, UART monitor | your module or one jumper |
| IR remote with your own NEC codes | IR LED driver |
| Self-test and device information | built in |

Not supported: NFC/RFID (needs a module and firmware), USB host, Bluetooth Classic.

## Quick start
1. [Publish and build](docs/publishing.md): GitHub upload, APK build, Vercel hosting.
2. [Wire the hardware](docs/wiring.md) using the [parts list](docs/components.md).
3. [Flash the firmware](docs/flashing.md).
4. [Use the device, website and app](docs/user-guide.md).

## Build
Run from the repository root.

| Target | Needs | Commands | Output |
|---|---|---|---|
| Website | Node 18+ | `node web/build.mjs` | `dist/` (Vercel does this for you) |
| Android APK | JDK 17, Android SDK (`ANDROID_HOME`) | `cd android && bash ./gradlew assembleDebug` | `android/app/build/outputs/apk/debug/app-debug.apk` |
| Firmware | Python 3, internet on first run | `pip install "platformio==6.1.*"` then `pio run -d firmware -e hardware` | `firmware/.pio/build/hardware/firmware.bin` |
| All, with release | a GitHub repository | upload the ZIP, see [publishing](docs/publishing.md) | GitHub Release |

Use `-e hardware_v10` for a DevKitC-1 v1.0 board.

## Simulator features on real hardware
The simulator runs the same screen code as the firmware. What differs:

| Feature | On the device |
|---|---|
| Wi-Fi, BLE, I2C, IR | Real hardware only; the simulator shows "Needs a real ESP32-S3" |
| Virtual bench inputs | Replaced by a switch on GPIO47 and a potentiometer on GPIO2 |
| Battery screen | Not possible with the current wiring and case: no battery sense or battery bay |
| Sound toggle, Reboot | Settings > Button sound; the board's RESET button |
| 3D model | A design preview. The case is not print-ready |
| NFC/RFID, USB host, Bluetooth Classic | Not possible without extra modules, wiring or a different chip |

## Layout
| Path | Contents |
|---|---|
| `firmware/` | PlatformIO project |
| `web/` | Website (`web/site`) and Vercel build script |
| `android/` | Android app (Java, no third-party libraries) |
| `enclosure/` | OpenSCAD sources and STL files (`premium/` is current) |
| `branding/` | Logo |
| `simulation/`, `tools/`, `prototype/` | Wokwi project, tests and generators, case viewer |
| `docs/` | Documentation |

## Developer commands
    python3 tools/check_pins.py
    g++ -std=c++17 -Ifirmware/include -Itools/sim tools/test_ui.cpp firmware/src/{menu,dashboard,display,gpio_lab,i2c_scanner,wifi_info,bluetooth_info,ir_remote,settings}.cpp -o /tmp/test_ui && /tmp/test_ui
    sh tools/build_wasm.sh        # rebuild web/site/simulator.html (clang + wasm-ld)
    python3 tools/make_wokwi.py   # refresh simulation/wokwi-web
    node web/build.mjs            # website into dist/

## Safety
Authorized, educational use only. No jamming, deauthentication, BadUSB, credential capture, card cloning,
replay or access bypass. See [SECURITY.md](SECURITY.md).

## License
[MIT](LICENSE), except `enclosure/premium/` and data derived from it (CC BY-SA 4.0).

## Developer
Abu Saeed Md. Abdullah · [Portfolio](https://isaeedx.vercel.app) · [PocketLab S3](https://github.com/abusaeed0389/PocketLab-S3)
