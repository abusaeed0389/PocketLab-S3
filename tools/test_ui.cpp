// Host test: drives the real UI code with simulated button presses.
#include <cstdio>
#include <cstdlib>
#include <string>
#include "sim/sim_platform.h"

static SimPlatform sim; static App app; static int checks = 0, fails = 0;
#define CHECK(x) do { checks++; if (!(x)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static void run(int ms) { for (int i = 0; i < ms; i += 5) { sim.st.now += 5; app.tick(); } }
static void press(uint8_t b, int hold = 60) { sim.st.btn = b; run(hold); sim.st.btn = 0; run(250); }
static void shot(const char* name) {
  FILE* f = fopen((std::string("shots/") + name + ".ppm").c_str(), "wb"); if (!f) return;
  fprintf(f, "P6 240 240 255\n");
  for (int i = 0; i < 240 * 240; i++) { uint16_t c = app.gfx.fb[i];
    unsigned char p[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)}; fwrite(p, 1, 3, f); }
  fclose(f);
}
static void openItem(int index) {   // from dashboard
  press(BTN_OK); CHECK(app.screen == SC_MENU);
  while (app.menuSel != index) press(BTN_DOWN);
  press(BTN_OK);
}
static void home() { press(BTN_OK, 900); CHECK(app.screen == SC_DASH); }

int main() {
  app.begin(&sim); run(600); shot("00_boot"); CHECK(app.screen == SC_BOOT);
  run(1600); CHECK(app.screen == SC_DASH); shot("01_dashboard");
  sim.st.btn = BTN_OK; run(10); sim.st.btn = 0; run(100); CHECK(app.screen == SC_DASH);  // bounce ignored
  press(BTN_OK); shot("02_menu"); CHECK(app.screen == SC_MENU);
  press(BTN_UP); CHECK(app.menuSel == 8); press(BTN_DOWN); CHECK(app.menuSel == 0);
  press(BTN_OK); CHECK(app.screen == SC_DASH);
  const Screen want[9] = {SC_DASH, SC_DEVICE, SC_GPIO, SC_I2C, SC_WIFI, SC_BT, SC_IR, SC_BATT, SC_SETTINGS};
  for (int i = 0; i < 9; i++) { openItem(i); CHECK(app.screen == want[i]); if (i) { press(BTN_LEFT); CHECK(app.screen == SC_MENU); press(BTN_LEFT); } CHECK(app.screen == SC_DASH); }

  openItem(1); shot("03_device"); home();
  openItem(2); press(BTN_OK); CHECK(sim.st.out == 100); press(BTN_DOWN); press(BTN_OK); press(BTN_RIGHT); CHECK(sim.st.out == 60);
  shot("04_gpio"); press(BTN_OK); press(BTN_LEFT); CHECK(app.screen == SC_MENU && sim.st.out == 0); home();
  openItem(3); press(BTN_OK); run(1000); CHECK(app.i2cDone && app.i2cCount == 3); shot("05_i2c");
  sim.st.i2cPresent = false; press(BTN_OK); run(1000); CHECK(app.i2cDone && app.i2cCount == 0); shot("05b_i2c_empty"); home();
  openItem(4); press(BTN_OK); CHECK(app.wifiState == 1); run(2000); CHECK(app.wifiState == 2 && app.wifiCount == 6); shot("06_wifi");
  press(BTN_DOWN); press(BTN_DOWN); CHECK(app.wifiTop == 2);
  sim.st.wifiFail = true; press(BTN_OK); CHECK(app.wifiState == 3); shot("06b_wifi_error"); sim.st.wifiFail = false; home();
  openItem(5); press(BTN_OK); CHECK(app.bleOn); press(BTN_RIGHT); run(1500); CHECK(app.bleState == 2 && app.bleCount == 1); shot("07_bluetooth"); home();
  openItem(6); press(BTN_DOWN); press(BTN_OK); CHECK(sim.st.irSentCmd == IR_KEYS[1].command);
  sim.st.ir = IrEvent{"NEC", 0, 0x45}; sim.st.irPending = true; run(300); CHECK(app.irHasRx); shot("08_ir"); home();
  openItem(7); shot("09_battery"); sim.st.battery = false; run(400); shot("09b_battery_missing"); sim.st.battery = true; home();
  openItem(8); shot("10_settings"); press(BTN_OK); press(BTN_LEFT); CHECK(sim.st.bright == 70); press(BTN_OK);
  CHECK(sim.st.saved.brightness == 70);
  press(BTN_DOWN); press(BTN_OK); press(BTN_RIGHT); press(BTN_OK); CHECK(app.cfg.theme == 1); shot("11_theme");
  press(BTN_DOWN); press(BTN_OK); CHECK(!app.cfg.sound);
  press(BTN_DOWN); press(BTN_OK); CHECK(!app.cfg.led); CHECK(sim.st.r == 0 && sim.st.g == 0 && sim.st.b == 0);
  press(BTN_DOWN); press(BTN_OK); press(BTN_RIGHT); press(BTN_OK); CHECK(app.cfg.ledColor == 1);
  press(BTN_DOWN); press(BTN_OK); CHECK(app.cfg.theme == 0 && app.cfg.brightness == 80 && app.cfg.sound);
  home();
  home(); openItem(2); press(BTN_BACK); CHECK(app.screen == SC_MENU); press(BTN_BACK); CHECK(app.screen == SC_DASH);
  openItem(2); app.gpioSel = 1; press(BTN_OK); CHECK(app.gpioEdit); press(BTN_BACK); CHECK(app.screen == SC_GPIO && !app.gpioEdit);
  sim.st.hardware = false; app.bleState = 0; app.wifiState = 0; home(); openItem(4); press(BTN_OK); CHECK(app.wifiState == 0); home();
  openItem(5); press(BTN_RIGHT); CHECK(app.bleState == 0); home();
  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
