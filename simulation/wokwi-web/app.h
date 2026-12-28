// Application state. Each screen is implemented in its own .cpp file as a
// draw function and a key handler.
#pragma once
#include "config.h"
#include "display.h"
#include "platform.h"

enum Screen { SC_BOOT, SC_DASH, SC_MENU, SC_DEVICE, SC_GPIO, SC_I2C, SC_WIFI, SC_BT, SC_IR, SC_BATT, SC_SETTINGS };
enum Key { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK };

static const int MAX_NETS = 16;
static const int MAX_I2C = 16;

class App {
public:
  Platform* hw = nullptr;
  Canvas gfx;
  Screen screen = SC_BOOT;
  Settings cfg{80, 0, true, true, 0};

  void begin(Platform* p);
  void tick();                         // call as often as possible; never blocks
  void go(Screen s, bool forward = true);
  void beep(int hz, int ms);
  const Theme& th() const { return THEMES[cfg.theme % THEME_COUNT]; }

  // shared widgets
  void header(const char* title);
  void footer(const char* hint);
  void row(int y, const char* label, const char* value, bool selected, bool editing = false);
  void errorBox(int y, const char* line1, const char* line2);

  // screen state
  int menuSel = 0, menuTop = 0;
  int gpioSel = 0, gpioPwm = 50; bool gpioOut = false, gpioEdit = false;
  bool i2cRunning = false, i2cDone = false; int i2cAddr = 8, i2cCount = 0; uint8_t i2cFound[MAX_I2C];
  int wifiState = 0 /*0 idle,1 scanning,2 done,3 error*/, wifiCount = 0, wifiTop = 0; WifiNet nets[MAX_NETS];
  uint32_t wifiStart = 0;
  bool bleOn = false, bleError = false;
  int bleState = 0, bleCount = 0, bleTop = 0; BleDev bleDevs[MAX_NETS];
  int irSel = 0; uint32_t irSentAt = 0; bool irHasRx = false; IrEvent irLast{};
  int setSel = 0; bool setEdit = false;

private:
  uint32_t bootAt = 0, lastDraw = 0, transAt = 0, rawAt = 0, repeatAt = 0, okAt = 0;
  int transDir = 1;
  uint8_t rawPrev = 0, held = 0; bool okLong = false, dirty = true;
  void input(uint32_t now);
  void key(Key k);
  void draw(uint32_t now);
  void updateLed();
};

void drawBoot(App&, uint32_t elapsed);
void drawDashboard(App&);      void keyDashboard(App&, Key);
void drawDevice(App&);         void keyDevice(App&, Key);
void drawMenu(App&);           void keyMenu(App&, Key);
void drawGpio(App&);           void keyGpio(App&, Key);
void drawI2c(App&);            void keyI2c(App&, Key);   void tickI2c(App&);
void drawWifi(App&);           void keyWifi(App&, Key);  void tickWifi(App&);
void drawBluetooth(App&);      void keyBluetooth(App&, Key);  void tickBluetooth(App&);
void drawIr(App&);             void keyIr(App&, Key);    void tickIr(App&);
void drawBattery(App&);        void keyBattery(App&, Key);
void drawSettings(App&);       void keySettings(App&, Key);
int batteryPercent(int millivolts);
