// Simulated hardware for the browser prototype and host tests (no libc).
#pragma once
#include "app.h"

struct SimState {
  uint32_t now = 0; uint8_t btn = 0; int bright = 80;
  int toneHz = 0; uint32_t toneUntil = 0; uint8_t r = 0, g = 0, b = 0;
  int out = 0 /*percent*/; bool in = false; int analog = 2048;
  bool i2cPresent = true, wifiFail = false, battery = true; int battMv = 3950;
  int irSentAddr = -1, irSentCmd = -1; bool irPending = false; IrEvent ir{};
  uint32_t scanAt = 0; bool hardware = true;   // tests use stand-in data; the website sets false
  uint32_t bleAt = 0; Settings saved{}; bool hasSaved = false; uint32_t flushes = 0;
};

class SimPlatform : public Platform {
public:
  SimState st;
  bool isSimulation() override { return true; }
  uint32_t millisNow() override { return st.now; }
  uint8_t buttons() override { return st.btn; }
  void flush(const uint16_t*) override { st.flushes++; }
  void setBacklight(int p) override { st.bright = p; }
  void tone(int hz, int ms) override { st.toneHz = hz; st.toneUntil = st.now + ms; }
  void rgb(uint8_t r, uint8_t g, uint8_t b) override { st.r = r; st.g = g; st.b = b; }
  void labWrite(bool on) override { st.out = on ? 100 : 0; }
  void labPwm(int p) override { st.out = p; }
  bool labRead() override { return st.in; }
  int labAnalog() override { return st.analog; }
  bool i2cProbe(uint8_t a) override { return st.i2cPresent && (a == 0x3C || a == 0x68 || a == 0x76); }
  bool wifiStartScan() override { if (st.wifiFail) return false; st.scanAt = st.now; return true; }
  int wifiScanResult(WifiNet* o, int max) override {
    if (st.now - st.scanAt < 1500) return -1;
    static const struct { const char* s; int r, c; bool l; } d[] = {
      {"Sim-HomeLab", -48, 1, true}, {"Sim-Workshop", -61, 6, true}, {"Sim-Guest", -67, 6, false},
      {"Sim-Printer", -74, 11, true}, {"Sim-Library", -79, 3, false}, {"Sim-Far-AP", -86, 9, true}};
    int n = 6 < max ? 6 : max;
    for (int i = 0; i < n; i++) {
      Str s; s.s(d[i].s);
      int j = 0; for (; s.b[j] && j < 23; j++) o[i].ssid[j] = s.b[j]; o[i].ssid[j] = 0;
      o[i].rssi = d[i].r; o[i].channel = d[i].c; o[i].secured = d[i].l; o[i].bssid[0] = 0; o[i].security[0] = 0;
    }
    return n;
  }
  bool bleSetAdvertising(bool) override { return true; }
  const char* bleAddress() override { return "--"; }
  bool bleStartScan() override { st.bleAt = st.now; return true; }
  int bleScanResult(BleDev* o, int) override {
    if (st.now - st.bleAt < 1000) return -1;
    o[0] = BleDev{"test-beacon", "00:00:00:00:00:01", -60};
    return 1;
  }
  const char* blePin() override { return "000000"; }
  bool hasHardware() override { return st.hardware; }
  void irSend(uint16_t a, uint8_t c) override { st.irSentAddr = a; st.irSentCmd = c; }
  bool irReceive(IrEvent& e) override { if (!st.irPending) return false; st.irPending = false; e = st.ir; return true; }
  BatteryState battery() override { return {st.battery, st.battMv}; }
  void facts(DeviceFacts& f) override {
    f.chip = "ESP32-S3 (sim)"; f.cores = 2; f.mhz = 240; f.flashKB = 8192; f.psramKB = 0;
    f.freeHeapKB = 214 - (st.now / 3000) % 4; f.tempC = 36 + (st.now / 5000) % 3;
    const char* m = "02:00:00:53:33:01"; int i = 0; for (; m[i]; i++) f.mac[i] = m[i]; f.mac[i] = 0;
  }
  bool loadSettings(Settings& s) override { if (st.hasSaved) s = st.saved; return st.hasSaved; }
  void saveSettings(const Settings& s) override { st.saved = s; st.hasSaved = true; }
};
