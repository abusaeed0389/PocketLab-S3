// Passive Wi-Fi information: lists nearby networks. Never connects or transmits attacks.
#include "app.h"

void tickWifi(App& a) {
  if (a.wifiState != 1) return;
  int n = a.hw->wifiScanResult(a.nets, MAX_NETS);
  if (n >= 0) { a.wifiCount = n; a.wifiState = 2; a.wifiTop = 0; }
  else if (n == -2 || a.hw->millisNow() - a.wifiStart > 25000) a.wifiState = 3;
}

void drawWifi(App& a) {
  a.header("Wi-Fi Info");
  const Theme& t = a.th();
  if (!a.hw->hasHardware()) { a.errorBox(90, "Needs a real ESP32-S3.", "No radio in the simulator."); a.footer("< back"); return; }
  if (a.wifiState == 0) a.gfx.textCenter(110, "Press OK to scan", t.text, 2);
  if (a.wifiState == 1) a.gfx.textCenter(110, "Scanning...", t.accent, 2);
  if (a.wifiState == 3) a.errorBox(90, "Wi-Fi scan failed.", "Press OK to try again.");
  if (a.wifiState == 2 && a.wifiCount == 0) a.errorBox(90, "No networks found.", "Move nearer a router, retry.");
  if (a.wifiState == 2)
    for (int i = 0; i < 4 && a.wifiTop + i < a.wifiCount; i++) {
      const WifiNet& n = a.nets[a.wifiTop + i];
      int y = 32 + i * 48;
      a.gfx.card(8, y, 224, 44, t.panel);
      a.gfx.text(16, y + 6, n.ssid[0] ? n.ssid : "(hidden)", t.text);
      a.gfx.text(16, y + 19, Str().s("ch ").i(n.channel).s("  ").i(n.rssi).s(" dBm  ").s(n.security), t.dim);
      a.gfx.text(16, y + 32, n.bssid, t.dim);
      int bars = n.rssi > -55 ? 4 : n.rssi > -67 ? 3 : n.rssi > -78 ? 2 : 1;
      for (int b = 0; b < 4; b++) a.gfx.rect(202 + b * 6, y + 22 - b * 4, 4, 6 + b * 4, b < bars ? t.accent : t.dim);
    }
  a.footer("OK scan   ^v scroll   < back");
}

void keyWifi(App& a, Key k) {
  if (k == K_OK && a.wifiState != 1 && a.hw->hasHardware()) {
    a.wifiStart = a.hw->millisNow();
    a.wifiState = a.hw->wifiStartScan() ? 1 : 3;
  }
  if (k == K_UP && a.wifiTop > 0) a.wifiTop--;
  if (k == K_DOWN && a.wifiTop + 4 < a.wifiCount) a.wifiTop++;
  if (k == K_LEFT) a.go(SC_MENU, false);
}
