// ESP32-S3 implementation of Platform (Arduino framework).
// Build flags: POCKETLAB_SIM=1 (Wokwi: ILI9341, no BLE) or 0 (real ST7789).
#ifdef ARDUINO
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_mac.h>
#include <Adafruit_GFX.h>
#ifndef POCKETLAB_SIM
#define POCKETLAB_SIM 1
#endif
#if POCKETLAB_SIM
#include <Adafruit_ILI9341.h>
#else
#include <Adafruit_ST7789.h>
#endif
#define SEND_LEDC_CHANNEL 2   // keep IR carrier off the tone() channel
#include <IRremote.hpp>
#include "config.h"
#include "display.h"
#include "hal_esp32.h"
#include "radio.h"

#if POCKETLAB_SIM
static Adafruit_ILI9341 tft(&SPI, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST);
static const int Y_OFF = 40;           // centre the 240x240 UI on a 240x320 panel
#else
static Adafruit_ST7789 tft(&SPI, -1, PIN_TFT_DC, PIN_TFT_RST);  // 7-pin module: no CS
static const int Y_OFF = 0;
#endif
static Preferences prefs;

class Esp32Platform : public Platform {
  uint32_t rowHash[SCREEN_H] = {0};
  uint16_t line[SCREEN_W];
  int bright = 80;
  bool forceRedraw = true;
  uint8_t lastRgb[3] = {1, 2, 3};
public:
  void begin() {
    Serial.begin(115200);
    const uint8_t btn[] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT, PIN_BTN_OK, PIN_BTN_BACK};
    for (uint8_t p : btn) pinMode(p, INPUT_PULLUP);
    pinMode(PIN_LAB_OUT, OUTPUT); pinMode(PIN_LAB_IN, INPUT_PULLDOWN);
    pinMode(PIN_BUZZER, OUTPUT);  pinMode(PIN_TFT_BL, OUTPUT);
    for (int f : {523, 659, 784}) { ::tone(PIN_BUZZER, f, 90); delay(110); }  // boot chime
    SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, POCKETLAB_SIM ? PIN_TFT_CS : -1);
#if POCKETLAB_SIM
    tft.begin(40000000);
    tft.setRotation(0);
    tft.fillScreen(0);
#else
    tft.init(240, 240, SPI_MODE3);
    tft.setSPISpeed(40000000);
    tft.setRotation(TFT_ROTATION);
    tft.fillScreen(0);
#endif
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setTimeOut(20);
    IrSender.begin(PIN_IR_TX);
    IrReceiver.begin(PIN_IR_RX, DISABLE_LED_FEEDBACK);
    radioBegin();
    prefs.begin("pocketlab", false);
  }
  bool isSimulation() override { return POCKETLAB_SIM; }
  uint32_t millisNow() override { return millis(); }
  uint8_t buttons() override {
    uint8_t m = 0;
    if (!digitalRead(PIN_BTN_UP)) m |= BTN_UP;
    if (!digitalRead(PIN_BTN_DOWN)) m |= BTN_DOWN;
    if (!digitalRead(PIN_BTN_LEFT)) m |= BTN_LEFT;
    if (!digitalRead(PIN_BTN_RIGHT)) m |= BTN_RIGHT;
    if (!digitalRead(PIN_BTN_OK)) m |= BTN_OK;
    if (!digitalRead(PIN_BTN_BACK)) m |= BTN_BACK;
    return m;
  }
  // Sends only rows that changed. In simulation the pixels are also dimmed,
  // because the simulated panel has no real backlight.
  void flush(const uint16_t* fb) override {
    for (int y = 0; y < SCREEN_H; y++) {
      const uint16_t* src = fb + y * SCREEN_W;
      uint32_t h = 2166136261u;
      for (int x = 0; x < SCREEN_W; x++) h = (h ^ src[x]) * 16777619u;
      if (!forceRedraw && h == rowHash[y]) continue;
      rowHash[y] = h;
      for (int x = 0; x < SCREEN_W; x++) {
        uint16_t c = src[x];
#if POCKETLAB_SIM
        int r = (c >> 11) * bright / 100, g = ((c >> 5) & 63) * bright / 100, b = (c & 31) * bright / 100;
        c = uint16_t((r << 11) | (g << 5) | b);
#endif
        line[x] = c;
      }
      tft.drawRGBBitmap(0, y + Y_OFF, line, SCREEN_W, 1);
    }
    forceRedraw = false;
  }
  void setBacklight(int pct) override { bright = pct; forceRedraw = true; analogWrite(PIN_TFT_BL, pct * 255 / 100); }
  void tone(int hz, int ms) override { ::tone(PIN_BUZZER, hz, ms); }
  void rgb(uint8_t r, uint8_t g, uint8_t b) override {
    if (r == lastRgb[0] && g == lastRgb[1] && b == lastRgb[2]) return;
    lastRgb[0] = r; lastRgb[1] = g; lastRgb[2] = b;
    analogWrite(PIN_RGB_R, r); analogWrite(PIN_RGB_G, g); analogWrite(PIN_RGB_B, b);
  }
  void labWrite(bool on) override { analogWrite(PIN_LAB_OUT, on ? 255 : 0); }
  void labPwm(int pct) override { analogWrite(PIN_LAB_OUT, pct * 255 / 100); }
  bool labRead() override { return digitalRead(PIN_LAB_IN); }
  int labAnalog() override { return analogRead(PIN_LAB_ADC); }
  bool i2cProbe(uint8_t a) override { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
  bool wifiStartScan() override { return wifiScanBegin(); }
  int wifiScanResult(WifiNet* out, int max) override {
    int n = wifiScanState();
    if (n < 0) return n;
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = wifiScanAt(i);
    return n;
  }
  bool bleSetAdvertising(bool on) override { return bleAdvertise(on); }
  const char* bleAddress() override { return bleOwnAddress(); }
  bool bleStartScan() override { return bleScanBegin(); }
  int bleScanResult(BleDev* out, int max) override {
    int n = bleScanState();
    if (n < 0) return n;
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = bleScanAt(i);
    return n;
  }
  const char* blePin() override { return blePairPin(); }
  bool hasHardware() override { return true; }
  void irSend(uint16_t a, uint8_t c) override {
    IrReceiver.stop();
    IrSender.sendNEC(a, c, 0);
    IrReceiver.start();
  }
  bool irReceive(IrEvent& e) override {
    if (!IrReceiver.decode()) return false;
    // cast: IRremote returns a flash-string type on some cores and const char* on others
    strlcpy(e.protocol, reinterpret_cast<const char*>(getProtocolString(IrReceiver.decodedIRData.protocol)), sizeof e.protocol);
    e.address = IrReceiver.decodedIRData.address;
    e.command = IrReceiver.decodedIRData.command;
    IrReceiver.resume();
    return true;
  }
  BatteryState battery() override {
#if BATTERY_FITTED
    return {true, int(analogReadMilliVolts(PIN_BATT_ADC) * BATT_DIVIDER)};
#else
    return {false, 0};
#endif
  }
  void facts(DeviceFacts& f) override {
    f.chip = ESP.getChipModel(); f.cores = ESP.getChipCores(); f.mhz = ESP.getCpuFreqMHz();
    f.flashKB = ESP.getFlashChipSize() / 1024; f.psramKB = ESP.getPsramSize() / 1024;
    f.freeHeapKB = ESP.getFreeHeap() / 1024; f.tempC = int(temperatureRead());
    uint8_t m[6]; esp_read_mac(m, ESP_MAC_WIFI_STA);
    snprintf(f.mac, sizeof f.mac, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  }
  bool loadSettings(Settings& s) override { return prefs.getBytes("cfg", &s, sizeof s) == sizeof s; }
  void saveSettings(const Settings& s) override { prefs.putBytes("cfg", &s, sizeof s); }
};

static Esp32Platform platform;
Platform* startPlatform() { platform.begin(); return &platform; }
#endif
