// Bluetooth LE: visibility of this device and a list of nearby advertisers.
// Scanning only listens to advertisements; it never connects to other devices.
#include "app.h"

void tickBluetooth(App& a) {
  if (a.bleState != 1) return;
  int n = a.hw->bleScanResult(a.bleDevs, MAX_NETS);
  if (n >= 0) { a.bleCount = n; a.bleState = 2; a.bleTop = 0; }
  else if (n == -2) a.bleState = 3;
}

void drawBluetooth(App& a) {
  a.header("Bluetooth LE");
  const Theme& t = a.th();
  if (!a.hw->hasHardware()) {
    a.errorBox(90, "Needs a real ESP32-S3.", "No radio in the simulator.");
    a.footer("< back");
    return;
  }
  a.row(32, "Visible (OK)", a.bleOn ? "ON" : "OFF", true);
  a.gfx.text(12, 66, Str().s("PIN for app: ").s(a.hw->blePin()), t.accent, 2);
  a.gfx.text(12, 86, a.hw->bleAddress(), t.dim);
  if (a.bleError) a.errorBox(100, "BLE is not available.", "Check the firmware build.");
  else if (a.bleState == 0) a.gfx.textCenter(140, "Press RIGHT to scan", t.text, 2);
  else if (a.bleState == 1) a.gfx.textCenter(140, "Scanning...", t.accent, 2);
  else if (a.bleState == 3) a.errorBox(120, "BLE scan failed.", "Press RIGHT to retry.");
  else if (!a.bleCount) a.errorBox(120, "No devices found.", "Press RIGHT to retry.");
  else
    for (int i = 0; i < 3 && a.bleTop + i < a.bleCount; i++) {
      const BleDev& d = a.bleDevs[a.bleTop + i];
      int y = 100 + i * 40;
      a.gfx.card(8, y, 224, 36, t.panel);
      a.gfx.text(16, y + 7, d.name[0] ? d.name : "(no name)", t.text);
      a.gfx.text(16, y + 22, Str().s(d.addr).s("  ").i(d.rssi).s(" dBm"), t.dim);
    }
  a.footer("> scan  ^v scroll  < back");
}

void keyBluetooth(App& a, Key k) {
  if (k == K_LEFT) { a.go(SC_MENU, false); return; }
  if (!a.hw->hasHardware()) return;
  if (k == K_OK) {
    bool want = !a.bleOn;
    a.bleError = !a.hw->bleSetAdvertising(want);
    if (!a.bleError) a.bleOn = want;
  }
  if (k == K_RIGHT && a.bleState != 1) a.bleState = a.hw->bleStartScan() ? 1 : 3;
  if (k == K_UP && a.bleTop > 0) a.bleTop--;
  if (k == K_DOWN && a.bleTop + 3 < a.bleCount) a.bleTop++;
}
