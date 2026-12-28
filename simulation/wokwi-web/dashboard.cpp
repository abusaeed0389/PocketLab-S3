// Boot animation, main dashboard and device information.
#include "app.h"

void drawBoot(App& a, uint32_t ms) {
  const Theme& t = a.th();
  int grow = ms > 500 ? 60 : int(ms * 60 / 500);
  a.gfx.card(120 - grow / 2 - 6, 78 - grow / 2 - 6, grow + 12, grow + 12, t.panel);
  if (grow >= 60) a.gfx.icon(96, 54, IC_CHIP, t.accent, 4);
  if (ms > 400) a.gfx.textCenter(126, "PocketLab S3", t.text, 3);
  if (ms > 700) a.gfx.textCenter(158, "learn. build. measure.", t.dim);
  int w = ms > 1700 ? 160 : int(ms * 160 / 1700);
  a.gfx.rect(40, 188, 160, 6, t.panel);
  a.gfx.rect(40, 188, w, 6, t.accent);
  a.gfx.textCenter(228, "any key to skip", t.dim);
}

static void tile(App& a, int x, int y, const char* label, const char* value) {
  const Theme& t = a.th();
  a.gfx.card(x, y, 108, 52, t.panel);
  a.gfx.rect(x + 8, y + 9, 3, 7, t.accent);
  a.gfx.text(x + 16, y + 9, label, t.dim);
  a.gfx.text(x + 8, y + 27, value, t.text, 2);
}

void drawDashboard(App& a) {
  const Theme& t = a.th();
  a.header("PocketLab");
  DeviceFacts f; a.hw->facts(f);
  uint32_t s = a.hw->millisNow() / 1000;
  Str up; up.u(s / 3600, 2).s(":").u(s / 60 % 60, 2).s(":").u(s % 60, 2);
  a.gfx.textCenter(40, up, t.accent, 4);
  a.gfx.textCenter(76, "uptime", t.dim);
  BatteryState b = a.hw->battery();
  tile(a, 8, 92, "BATTERY", b.available ? (const char*)Str().u(batteryPercent(b.millivolts)).s("%") : "USB");
  tile(a, 124, 92, "FREE RAM", a.hw->hasHardware() ? (const char*)Str().u(f.freeHeapKB).s(" KB") : "--");
  tile(a, 8, 150, "CHIP TEMP", a.hw->hasHardware() ? (const char*)Str().i(f.tempC).s(" C") : "--");
  tile(a, 124, 150, "WI-FI", a.wifiState == 2 ? (const char*)Str().i(a.wifiCount).s(" nets") : (a.wifiState == 1 ? "scan..." : "idle"));
  a.gfx.card(60, 208, 120, 16, t.accent);
  a.gfx.textCenter(212, "OK = MENU", t.bg);
  a.footer(a.hw->hasHardware() ? "hold OK: home" : "simulator: no readings");
}

void keyDashboard(App& a, Key k) { if (k == K_OK || k == K_RIGHT) a.go(SC_MENU); }

void drawDevice(App& a) {
  a.header("Device Info");
  DeviceFacts f; a.hw->facts(f);
  const Theme& t = a.th();
  const char* labels[] = {"Chip", "Cores / clock", "Flash", "PSRAM", "Free heap", "MAC", "Firmware"};
  Str v[7];
  v[0].s(f.chip);
  v[1].i(f.cores).s(" x ").i(f.mhz).s(" MHz");
  v[2].u(f.flashKB / 1024).s(" MB");
  if (f.psramKB) v[3].u(f.psramKB / 1024).s(" MB"); else v[3].s("none");
  v[4].u(f.freeHeapKB).s(" KB");
  v[5].s(f.mac);
  v[6].s(FW_VERSION);
  if (!a.hw->hasHardware()) for (int i = 0; i < 6; i++) { v[i] = Str(); v[i].s("--"); }
  for (int i = 0; i < 7; i++) {
    a.gfx.card(8, 32 + i * 27, 224, 24, t.panel);
    a.gfx.text(14, 41 + i * 27, labels[i], t.dim);
    a.gfx.textRight(226, 41 + i * 27, v[i], t.text);
  }
  a.footer("< back");
}

void keyDevice(App& a, Key k) { if (k == K_LEFT) a.go(SC_MENU, false); }
