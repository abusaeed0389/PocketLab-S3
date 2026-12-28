// Hardware abstraction. The UI code talks only to this interface, so the same
// screens run on the ESP32-S3, in the browser simulator and in host tests.
#pragma once
#include <stdint.h>

enum ButtonBit : uint8_t { BTN_UP=1, BTN_DOWN=2, BTN_LEFT=4, BTN_RIGHT=8, BTN_OK=16, BTN_BACK=32 };

struct DeviceFacts {
  const char* chip; int cores; int mhz; uint32_t flashKB; uint32_t psramKB;
  uint32_t freeHeapKB; int tempC; char mac[18];
};
struct WifiNet { char ssid[33]; int rssi; int channel; bool secured; char bssid[18]; char security[12]; };
struct BleDev { char name[24]; char addr[18]; int rssi; };
struct BatteryState { bool available; int millivolts; };
struct IrEvent { char protocol[10]; uint16_t address; uint8_t command; };
struct Settings { uint8_t brightness; uint8_t theme; bool sound; bool led; uint8_t ledColor; };

class Platform {
public:
  virtual bool isSimulation() = 0;
  virtual uint32_t millisNow() = 0;
  virtual uint8_t buttons() = 0;                       // raw ButtonBit mask
  virtual void flush(const uint16_t* fb) = 0;          // 240x240 RGB565
  virtual void setBacklight(int percent) = 0;
  virtual void tone(int hz, int ms) = 0;               // must not block
  virtual void rgb(uint8_t r, uint8_t g, uint8_t b) = 0;
  virtual void labWrite(bool on) = 0;
  virtual void labPwm(int percent) = 0;
  virtual bool labRead() = 0;
  virtual int  labAnalog() = 0;                        // 0..4095
  virtual bool i2cProbe(uint8_t address) = 0;
  virtual bool wifiStartScan() = 0;
  virtual int  wifiScanResult(WifiNet* out, int max) = 0; // -1 running, -2 failed
  virtual bool bleSetAdvertising(bool on) = 0;
  virtual const char* bleAddress() = 0;
  virtual bool bleStartScan() = 0;
  virtual int  bleScanResult(BleDev* out, int max) = 0; // -1 running, -2 failed
  virtual const char* blePin() = 0;                    // code a BLE client must send
  virtual bool hasHardware() = 0;                      // false in the browser simulator
  virtual void irSend(uint16_t address, uint8_t command) = 0;
  virtual bool irReceive(IrEvent& out) = 0;
  virtual BatteryState battery() = 0;
  virtual void facts(DeviceFacts& out) = 0;
  virtual bool loadSettings(Settings& s) = 0;
  virtual void saveSettings(const Settings& s) = 0;
};
