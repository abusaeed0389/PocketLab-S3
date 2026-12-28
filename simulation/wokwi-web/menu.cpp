// Menu, input handling, navigation and screen transitions.
#include "app.h"

struct Item { const char* name; Icon icon; Screen screen; };
static const Item ITEMS[] = {
  {"Dashboard",   IC_HOME, SC_DASH},  {"Device Info", IC_CHIP, SC_DEVICE},
  {"GPIO Lab",    IC_PINS, SC_GPIO},  {"I2C Scanner", IC_BUS,  SC_I2C},
  {"Wi-Fi Info",  IC_WIFI, SC_WIFI},  {"Bluetooth",   IC_BT,   SC_BT},
  {"IR Remote",   IC_IR,   SC_IR},    {"Battery",     IC_BATT, SC_BATT},
  {"Settings",    IC_GEAR, SC_SETTINGS},
};
static const int ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);
static const int VISIBLE = 5;

void drawMenu(App& a) {
  const Theme& t = a.th();
  a.header("Menu");
  for (int i = 0; i < VISIBLE; i++) {
    int n = a.menuTop + i, y = 32 + i * 36;
    bool sel = n == a.menuSel;
    a.gfx.card(8, y, 218, 32, sel ? t.accent : t.panel);
    a.gfx.icon(16, y + 4, ITEMS[n].icon, sel ? t.bg : t.accent);
    a.gfx.text(50, y + 9, ITEMS[n].name, sel ? t.bg : t.text, 2);
  }
  a.gfx.rect(232, 32, 3, VISIBLE * 36 - 4, t.panel);
  int h = (VISIBLE * 36 - 4) * VISIBLE / ITEM_COUNT;
  a.gfx.rect(232, 32 + (VISIBLE * 36 - 4 - h) * a.menuTop / (ITEM_COUNT - VISIBLE), 3, h, t.accent);
  a.footer("OK open   < dashboard");
}

void keyMenu(App& a, Key k) {
  if (k == K_UP)   a.menuSel = (a.menuSel + ITEM_COUNT - 1) % ITEM_COUNT;
  if (k == K_DOWN) a.menuSel = (a.menuSel + 1) % ITEM_COUNT;
  if (a.menuSel < a.menuTop) a.menuTop = a.menuSel;
  if (a.menuSel >= a.menuTop + VISIBLE) a.menuTop = a.menuSel - VISIBLE + 1;
  if (k == K_OK || k == K_RIGHT) a.go(ITEMS[a.menuSel].screen);
  if (k == K_LEFT) a.go(SC_DASH, false);
}

void App::begin(Platform* p) {
  hw = p;
  Settings s;
  if (hw->loadSettings(s) && s.brightness >= 10 && s.brightness <= 100 && s.theme < THEME_COUNT && s.ledColor < 4) cfg = s;
  hw->setBacklight(cfg.brightness);
  bootAt = hw->millisNow();
  if (!hw->isSimulation()) bleOn = hw->bleSetAdvertising(true);   // so the app can find it
  screen = SC_BOOT;
  beep(880, 60);
}

void App::beep(int hz, int ms) { if (cfg.sound) hw->tone(hz, ms); }

void App::go(Screen s, bool forward) {
  screen = s; transAt = hw->millisNow(); transDir = forward ? 1 : -1; dirty = true;
  gpioEdit = false; setEdit = false;
}

void App::header(const char* title) {
  const Theme& t = th();
  gfx.rect(0, 0, SCREEN_W, 24, t.panel);
  gfx.rect(0, 24, SCREEN_W, 2, t.accent);
  gfx.text(8, 5, title, t.text, 2);
  // connection + battery indicators
  if (bleOn) gfx.icon(150, 6, IC_BT, t.accent, 1);
  gfx.icon(166, 6, IC_WIFI, wifiState == 1 ? t.accent : (wifiState == 2 ? t.good : t.dim), 1);
  BatteryState b = hw->battery();
  int pct = b.available ? batteryPercent(b.millivolts) : 0;
  gfx.rect(184, 7, 22, 11, t.dim); gfx.rect(206, 10, 2, 5, t.dim); gfx.rect(185, 8, 20, 9, t.panel);
  if (b.available) gfx.rect(186, 9, 18 * pct / 100, 7, pct > 20 ? t.good : t.bad);
  if (hw->isSimulation()) gfx.text(214, 9, "SIM", t.accent);
  else if (b.available) gfx.textRight(236, 9, Str().u(pct).s("%"), t.text);
  else gfx.text(214, 9, "USB", t.dim);
}

void App::footer(const char* hint) { gfx.textCenter(228, hint, th().dim); }

void App::row(int y, const char* label, const char* value, bool sel, bool editing) {
  const Theme& t = th();
  gfx.card(8, y, 224, 28, sel ? t.accent : t.panel);
  if (sel && !editing) gfx.card(10, y + 2, 220, 24, t.panel);
  uint16_t fg = editing ? t.bg : t.text;
  gfx.text(16, y + 10, label, fg);
  gfx.textRight(224, y + 7, value, editing ? t.bg : t.accent, 2);
}

void App::errorBox(int y, const char* l1, const char* l2) {
  const Theme& t = th();
  gfx.card(8, y, 224, 44, t.bad);
  gfx.card(10, y + 2, 220, 40, t.panel);
  gfx.text(18, y + 10, l1, t.bad);
  gfx.text(18, y + 26, l2, t.text);
}

void App::input(uint32_t now) {
  uint8_t raw = hw->buttons();
  if (raw != rawPrev) { rawPrev = raw; rawAt = now; }
  if (now - rawAt < 20) return;                      // debounce
  uint8_t pressed = raw & ~held, released = held & ~raw;
  held = raw;
  static const uint8_t bits[4] = {BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT};
  for (int i = 0; i < 4; i++)
    if (pressed & bits[i]) { key(Key(i)); repeatAt = now + 400; }
  if (now >= repeatAt)                               // auto-repeat for up/down only
    for (int i = 0; i < 2; i++)
      if (held & bits[i]) { key(Key(i)); repeatAt = now + 130; }
  if (pressed & BTN_BACK) {
    if (screen == SC_BOOT) go(SC_DASH);
    else if (gpioEdit || setEdit) key(K_OK);          // leave edit mode
    else if (screen != SC_DASH) key(K_LEFT);
  }
  if (pressed & BTN_OK) { okAt = now; okLong = false; }
  if ((held & BTN_OK) && !okLong && now - okAt > 700) {  // long OK = dashboard
    okLong = true; if (screen != SC_BOOT) { beep(600, 40); go(SC_DASH, false); }
  }
  if ((released & BTN_OK) && !okLong) key(K_OK);
}

void App::key(Key k) {
  dirty = true;
  if (screen == SC_BOOT) { go(SC_DASH); return; }
  beep(k == K_OK ? 1500 : 1100, 15);
  switch (screen) {
    case SC_DASH: keyDashboard(*this, k); break;   case SC_MENU: keyMenu(*this, k); break;
    case SC_DEVICE: keyDevice(*this, k); break;    case SC_GPIO: keyGpio(*this, k); break;
    case SC_I2C: keyI2c(*this, k); break;          case SC_WIFI: keyWifi(*this, k); break;
    case SC_BT: keyBluetooth(*this, k); break;     case SC_IR: keyIr(*this, k); break;
    case SC_BATT: keyBattery(*this, k); break;     case SC_SETTINGS: keySettings(*this, k); break;
    default: break;
  }
}

void App::draw(uint32_t now) {
  gfx.ox = 0;
  gfx.clear(th().bg);
  uint32_t dt = now - transAt;
  if (dt < 160) gfx.ox = transDir * int(160 - dt) / 2;   // slide-in
  switch (screen) {
    case SC_BOOT: drawBoot(*this, now - bootAt); break;
    case SC_DASH: drawDashboard(*this); break;   case SC_MENU: drawMenu(*this); break;
    case SC_DEVICE: drawDevice(*this); break;    case SC_GPIO: drawGpio(*this); break;
    case SC_I2C: drawI2c(*this); break;          case SC_WIFI: drawWifi(*this); break;
    case SC_BT: drawBluetooth(*this); break;     case SC_IR: drawIr(*this); break;
    case SC_BATT: drawBattery(*this); break;     case SC_SETTINGS: drawSettings(*this); break;
  }
  hw->flush(gfx.fb);
}

void App::updateLed() {
  if (!cfg.led) { hw->rgb(0, 0, 0); return; }
  static const uint8_t c[4][3] = {{255,110,10},{0,0,200},{200,200,200},{150,0,180}};
  if (i2cRunning || wifiState == 1) hw->rgb(0, 0, 255);
  else if (wifiState == 3 || bleError) hw->rgb(255, 0, 0);
  else hw->rgb(c[cfg.ledColor][0], c[cfg.ledColor][1], c[cfg.ledColor][2]);
}

void App::tick() {
  uint32_t now = hw->millisNow();
  input(now);
  if (screen == SC_BOOT && now - bootAt > 1800) go(SC_DASH);
  tickI2c(*this); tickWifi(*this); tickBluetooth(*this); tickIr(*this);
  updateLed();
  bool animating = screen == SC_BOOT || now - transAt < 200 || i2cRunning;
  uint32_t period = animating ? 33 : 250;
  if (dirty || now - lastDraw >= period) { dirty = false; lastDraw = now; draw(now); }
}
