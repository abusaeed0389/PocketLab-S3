// Settings (brightness, theme, sound, LED) and the battery screen.
#include "app.h"

int batteryPercent(int mv) {
  int p = (mv - BATT_EMPTY_MV) * 100 / (BATT_FULL_MV - BATT_EMPTY_MV);
  return p < 0 ? 0 : p > 100 ? 100 : p;
}

void drawBattery(App& a) {
  a.header("Battery");
  const Theme& t = a.th();
  BatteryState b = a.hw->battery();
  if (!b.available) {
    a.errorBox(70, "Battery sense not fitted.", "Set BATTERY_FITTED in config.h");
    a.gfx.textCenter(140, "Running on USB power.", t.text);
  } else {
    int p = batteryPercent(b.millivolts);
    a.gfx.card(40, 48, 150, 70, t.dim);
    a.gfx.rect(190, 68, 10, 30, t.dim);
    a.gfx.rect(43, 51, 144, 64, t.bg);
    a.gfx.rect(46, 54, 138 * p / 100, 58, p > 20 ? t.good : t.bad);
    a.gfx.textCenter(132, Str().u(p).s("%"), t.accent, 4);
    a.gfx.textCenter(172, Str().i(b.millivolts / 1000).s(".").u(b.millivolts % 1000 / 10, 2).s(" V"), t.text, 2);
    a.gfx.textCenter(198, p > 20 ? "Estimate from voltage only." : "LOW: charge soon.", p > 20 ? t.dim : t.bad);
    if (a.hw->isSimulation()) a.gfx.textCenter(212, "(simulated battery)", t.dim);
  }
  a.footer("< back");
}

void keyBattery(App& a, Key k) { if (k == K_LEFT) a.go(SC_MENU, false); }

static const char* const LED_NAMES[4] = {"orange", "blue", "white", "violet"};

void drawSettings(App& a) {
  a.header("Settings");
  const Theme& t = a.th();
  const Settings& c = a.cfg;
  a.row(32, "Brightness", Str().i(c.brightness).s("%"), a.setSel == 0, a.setSel == 0 && a.setEdit);
  a.row(64, "Theme", THEMES[c.theme].name, a.setSel == 1, a.setSel == 1 && a.setEdit);
  a.row(96, "Button sound", c.sound ? "ON" : "OFF", a.setSel == 2);
  a.row(128, "Status LED", c.led ? "ON" : "OFF", a.setSel == 3);
  a.row(160, "LED colour", LED_NAMES[c.ledColor], a.setSel == 4, a.setSel == 4 && a.setEdit);
  a.row(192, "Reset defaults", "", a.setSel == 5);
  a.footer(a.setEdit ? "<> change   OK save" : "OK select   < back");
  (void)t;
}

void keySettings(App& a, Key k) {
  Settings& c = a.cfg;
  if (a.setEdit) {
    int d = (k == K_RIGHT || k == K_UP) ? 1 : (k == K_LEFT || k == K_DOWN) ? -1 : 0;
    if (a.setSel == 0 && d) {
      int v = c.brightness + d * 10;
      c.brightness = uint8_t(v < 10 ? 10 : v > 100 ? 100 : v);
      a.hw->setBacklight(c.brightness);
    }
    if (a.setSel == 1) c.theme = uint8_t((c.theme + THEME_COUNT + d) % THEME_COUNT);
    if (a.setSel == 4) c.ledColor = uint8_t((c.ledColor + 4 + d) % 4);
    if (k == K_OK) { a.setEdit = false; a.hw->saveSettings(c); }
    return;
  }
  if (k == K_UP) a.setSel = (a.setSel + 5) % 6;
  if (k == K_DOWN) a.setSel = (a.setSel + 1) % 6;
  if (k == K_OK) {
    if (a.setSel == 2) c.sound = !c.sound;
    else if (a.setSel == 3) c.led = !c.led;
    else if (a.setSel == 5) { c = Settings{80, 0, true, true, 0}; a.hw->setBacklight(c.brightness); }
    else { a.setEdit = true; return; }
    a.hw->saveSettings(c);
  }
  if (k == K_LEFT) a.go(SC_MENU, false);
}
