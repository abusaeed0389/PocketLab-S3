# Wokwi simulation

**Not yet run in Wokwi or compiled against the Arduino libraries** - no toolchain was available when this was written.

## A. In a web browser (nothing to install)
1. Open https://wokwi.com/projects/new/esp32-s3 .
2. Replace the `diagram.json` tab contents with `wokwi-web/diagram.json`.
3. Use the file menu (arrow next to the tabs) to upload every other file in `wokwi-web/`
   (`.h`, `.cpp`, `libraries.txt`) and replace `sketch.ino`.
4. Press the green play button.

## B. VS Code + PlatformIO
1. Install VS Code, the PlatformIO extension and the Wokwi extension (needs a free Wokwi licence).
2. Build: `cd firmware && pio run -e wokwi`
3. Open the `simulation` folder in VS Code, press F1, choose **Wokwi: Start Simulator**.

## Controls
Arrow keys and Enter are bound to the five buttons. Click the IR remote while the IR screen is open;
slide the switch and turn the potentiometer for the GPIO Lab. Hold OK for the dashboard.

## What differs from real hardware
- Display is Wokwi's ILI9341 (240x320); the 240x240 UI sits in the middle. Real build uses ST7789.
- Bluetooth is unavailable and no battery is reported (`POCKETLAB_SIM=1`). Brightness is done by dimming pixels.
- The Wi-Fi scan shows whatever networks Wokwi provides.
- After editing firmware, run `python3 tools/make_wokwi.py` to refresh `wokwi-web/`.
