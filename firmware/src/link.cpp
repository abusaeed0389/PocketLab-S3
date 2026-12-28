// See docs/protocol.md. Only fixed lab pins can be driven; Wi-Fi is listen-only.
#ifdef ARDUINO
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include "config.h"
#include "link.h"
#include "radio.h"
#define USE_IRREMOTE_HPP_AS_PLAIN_INCLUDE   // the library body is compiled in hal_esp32.cpp
#include <IRremote.hpp>

#ifndef POCKETLAB_SIM
#define POCKETLAB_SIM 1
#endif

struct Channel { bool ble; String line; bool authed; };
static Channel usb{false, "", true};          // a cable already means physical access
static Channel air{true, "", false};
static uint8_t pinFails = 0;
static uint32_t lockedUntil = 0;

static Channel* wifiWaiter = nullptr;
static Channel* bleWaiter = nullptr;
static uint32_t wifiSeen = 0, bleSeen = 0;
static Channel* uartOwner = nullptr;          // UART lab borrows GPIO47 (RX) and GPIO42 (TX)

// ---------- tiny JSON helpers (flat objects only) ----------
static String quote(const char* s) {
  String o = "\"";
  for (; *s; s++) {
    uint8_t c = (uint8_t)*s;
    if (c == '"' || c == '\\') { o += '\\'; o += (char)c; }
    else if (c < 32 || c == 127) { char b[7]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
    else o += (char)c;
  }
  return o + "\"";
}
static bool field(const String& json, const char* key, String& out) {
  String k = String("\"") + key + "\":";
  int i = json.indexOf(k);
  if (i < 0) return false;
  i += k.length();
  while (i < (int)json.length() && json[i] == ' ') i++;
  out = "";
  if (json[i] == '"') {
    for (i++; i < (int)json.length() && json[i] != '"'; i++) {
      if (json[i] == '\\' && i + 1 < (int)json.length()) {
        char e = json[++i];
        out += e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e;
      } else out += json[i];
    }
  } else {
    while (i < (int)json.length() && json[i] != ',' && json[i] != '}') out += json[i++];
  }
  return true;
}
static long number(const String& json, const char* key, long fallback) {
  String v;
  return field(json, key, v) ? v.toInt() : fallback;
}

static void send(Channel& ch, const String& json) {
  if (ch.ble) bleSendLine(json); else Serial.println(json);
}
static void fail(Channel& ch, const char* cmd, const char* code) {
  send(ch, "{\"ev\":\"error\",\"cmd\":" + quote(cmd) + ",\"code\":" + quote(code) + "}");
}

static void uartStop() {
  if (!uartOwner) return;
  Serial1.end();
  uartOwner = nullptr;
  pinMode(PIN_LAB_OUT, OUTPUT); digitalWrite(PIN_LAB_OUT, LOW);
  pinMode(PIN_LAB_IN, INPUT_PULLDOWN);
}

static void sendInfo(Channel& ch, const char* ev) {
  String s = String("{\"ev\":\"") + ev + "\",\"name\":\"" DEVICE_NAME "\",\"fw\":\"" FW_VERSION "\"";
  s += ",\"board\":" + String(BOARD_REV) + ",\"sim\":" + (POCKETLAB_SIM ? "true" : "false");
  s += ",\"chip\":" + quote(ESP.getChipModel()) + ",\"mhz\":" + String(ESP.getCpuFreqMHz());
  s += ",\"flashMB\":" + String(ESP.getFlashChipSize() / 1048576) + ",\"psramMB\":" + String(ESP.getPsramSize() / 1048576);
  s += ",\"heapKB\":" + String(ESP.getFreeHeap() / 1024) + ",\"tempC\":" + String((int)temperatureRead());
  s += ",\"uptime\":" + String(millis() / 1000) + ",\"ble\":" + (bleSupported() ? "true" : "false") + "}";
  send(ch, s);
}

static void sendPins(Channel& ch) {
  String s = "{\"ev\":\"gpio\",\"in47\":";
  s += uartOwner ? -1 : digitalRead(PIN_LAB_IN);
  s += ",\"out42\":"; s += uartOwner ? -1 : digitalRead(PIN_LAB_OUT);
  s += ",\"adc2\":" + String(analogRead(PIN_LAB_ADC));
  s += ",\"mv2\":" + String(analogReadMilliVolts(PIN_LAB_ADC));
  const uint8_t btn[] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT, PIN_BTN_OK, PIN_BTN_BACK};
  s += ",\"buttons\":[";
  for (int i = 0; i < 6; i++) { if (i) s += ','; s += digitalRead(btn[i]) ? '0' : '1'; }
  send(ch, s + "]}");
}

static void i2cScan(Channel& ch) {
  String s = "{\"ev\":\"i2c\",\"addresses\":[";
  bool first = true;
  for (uint8_t a = 8; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { if (!first) s += ','; s += String(a); first = false; }
  }
  send(ch, s + "]}");
}

// Needs a jumper from GPIO42 (MOSI) to GPIO47 (MISO). Uses the second SPI bus.
static void spiLoopback(Channel& ch) {
  SPIClass bus(HSPI);
  bus.begin(PIN_LAB_ADC /*SCK*/, PIN_LAB_IN /*MISO*/, PIN_LAB_OUT /*MOSI*/, -1);
  const uint8_t pattern[] = {0x00, 0xFF, 0xA5, 0x5A, 0x3C, 0xC3, 0x01, 0x80};
  int ok = 0;
  bus.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  for (uint8_t b : pattern) if (bus.transfer(b) == b) ok++;
  bus.endTransaction();
  bus.end();
  pinMode(PIN_LAB_OUT, OUTPUT); digitalWrite(PIN_LAB_OUT, LOW);
  pinMode(PIN_LAB_IN, INPUT_PULLDOWN);
  send(ch, "{\"ev\":\"spi\",\"matched\":" + String(ok) + ",\"total\":8}");
}

static void selfTest(Channel& ch) {
  Wire.beginTransmission((uint8_t)0x08);
  int bus = Wire.endTransmission();                    // 2 = no answer (bus fine), 4/5 = stuck
  bool stuckButton = false;
  const uint8_t btn[] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT, PIN_BTN_OK, PIN_BTN_BACK};
  for (uint8_t p : btn) stuckButton |= !digitalRead(p);
  tone(PIN_BUZZER, 1200, 120);
  String s = "{\"ev\":\"selftest\",\"flash\":";
  s += ESP.getFlashChipSize() >= 8 * 1048576 ? "true" : "false";
  s += ",\"psram\":"; s += ESP.getPsramSize() > 0 ? "true" : "false";
  s += ",\"heap\":"; s += ESP.getFreeHeap() > 50000 ? "true" : "false";
  s += ",\"i2cBus\":"; s += (bus == 0 || bus == 2) ? "true" : "false";
  s += ",\"buttonsReleased\":"; s += stuckButton ? "false" : "true";
  send(ch, s + "}");
}

static void handle(Channel& ch, const String& line) {
  String cmd;
  if (!field(line, "cmd", cmd)) return;
  const char* c = cmd.c_str();

  if (cmd == "auth") {
    String pin; field(line, "pin", pin);
    if (millis() < lockedUntil) return fail(ch, c, "locked");
    if (pin == blePairPin()) { ch.authed = true; pinFails = 0; return sendInfo(ch, "hello"); }
    if (++pinFails >= 5) { pinFails = 0; lockedUntil = millis() + 60000; }
    return fail(ch, c, "bad_pin");
  }
  if (!ch.authed) return fail(ch, c, "auth_required");

  if (cmd == "hello") return sendInfo(ch, "hello");
  if (cmd == "info") return sendInfo(ch, "info");
  if (cmd == "wifi.scan") {
    if (!wifiScanBegin()) return fail(ch, c, "scan_failed");
    wifiWaiter = &ch;
    return send(ch, "{\"ev\":\"wifi.scanning\"}");
  }
  if (cmd == "ble.scan") {
    if (!bleSupported()) return fail(ch, c, "unsupported");
    if (!bleScanBegin()) return fail(ch, c, "scan_failed");
    bleWaiter = &ch;
    return send(ch, "{\"ev\":\"ble.scanning\"}");
  }
  if (cmd == "ble.adv") {
    if (!bleAdvertise(number(line, "on", 1) != 0)) return fail(ch, c, "unsupported");
    return send(ch, String("{\"ev\":\"ble.adv\",\"on\":") + (bleIsAdvertising() ? "true" : "false") + "}");
  }
  if (cmd == "gpio.read") return sendPins(ch);
  if (cmd == "gpio.write") {
    if (uartOwner) return fail(ch, c, "pin_busy");
    long pwm = constrain(number(line, "percent", number(line, "value", 0) ? 100 : 0), 0, 100);
    analogWrite(PIN_LAB_OUT, pwm * 255 / 100);
    return sendPins(ch);
  }
  if (cmd == "i2c.scan") return i2cScan(ch);
  if (cmd == "spi.test") { if (uartOwner) return fail(ch, c, "pin_busy"); return spiLoopback(ch); }
  if (cmd == "selftest") return selfTest(ch);
  if (cmd == "uart.start") {
    long baud = number(line, "baud", 115200);
    if (baud < 300 || baud > 921600) return fail(ch, c, "bad_value");
    uartStop();
    Serial1.begin(baud, SERIAL_8N1, PIN_LAB_IN, PIN_LAB_OUT);
    uartOwner = &ch;
    return send(ch, "{\"ev\":\"uart.open\",\"baud\":" + String(baud) + "}");
  }
  if (cmd == "uart.send") {
    if (!uartOwner) return fail(ch, c, "uart_closed");
    String data; field(line, "data", data);
    Serial1.print(data);
    return;
  }
  if (cmd == "uart.stop") { uartStop(); return send(ch, "{\"ev\":\"uart.closed\"}"); }
  if (cmd == "ir.keys") {
    String s = "{\"ev\":\"ir.keys\",\"keys\":[";
    for (int i = 0; i < IR_KEY_COUNT; i++) { if (i) s += ','; s += quote(IR_KEYS[i].name); }
    return send(ch, s + "]}");
  }
  if (cmd == "ir.send") {                               // only the codes listed in config.h
    long i = number(line, "index", -1);
    if (i < 0 || i >= IR_KEY_COUNT) return fail(ch, c, "bad_value");
    IrReceiver.stop();
    IrSender.sendNEC(IR_KEYS[i].address, IR_KEYS[i].command, 0);
    IrReceiver.start();
    return send(ch, "{\"ev\":\"ir.sent\",\"index\":" + String(i) + "}");
  }
  fail(ch, c, "unknown_command");
}

static void feed(Channel& ch, char c) {
  if (c == '\n') { if (ch.line.length()) handle(ch, ch.line); ch.line = ""; }
  else if (c != '\r') { if (ch.line.length() < 300) ch.line += c; else ch.line = ""; }
}

void linkBegin() { usb.line.reserve(300); air.line.reserve(300); }

void linkPoll() {
  while (Serial.available()) feed(usb, (char)Serial.read());
  char c;
  while (bleReadByte(c)) feed(air, c);
  if (!bleClientConnected() && air.authed) {            // forget the session on disconnect
    air.authed = false; air.line = "";
    if (uartOwner == &air) uartStop();
    if (wifiWaiter == &air) wifiWaiter = nullptr;
    if (bleWaiter == &air) bleWaiter = nullptr;
  }

  if (wifiScanGeneration() != wifiSeen) {
    wifiSeen = wifiScanGeneration();
    if (wifiWaiter) {
      int n = wifiScanState();
      if (n < 0) fail(*wifiWaiter, "wifi.scan", "scan_failed");
      else {
        for (int i = 0; i < n; i++) {
          const WifiNet& w = wifiScanAt(i);
          send(*wifiWaiter, "{\"ev\":\"wifi.net\",\"ssid\":" + quote(w.ssid) + ",\"bssid\":" + quote(w.bssid) +
               ",\"rssi\":" + String(w.rssi) + ",\"channel\":" + String(w.channel) + ",\"security\":" + quote(w.security) + "}");
        }
        send(*wifiWaiter, "{\"ev\":\"wifi.done\",\"count\":" + String(n) + "}");
      }
      wifiWaiter = nullptr;
    }
  }
  if (bleScanGeneration() != bleSeen) {
    bleSeen = bleScanGeneration();
    if (bleWaiter) {
      int n = bleScanState();
      if (n < 0) fail(*bleWaiter, "ble.scan", "scan_failed");
      else {
        for (int i = 0; i < n; i++) {
          const BleDev& d = bleScanAt(i);
          send(*bleWaiter, "{\"ev\":\"ble.dev\",\"name\":" + quote(d.name) + ",\"address\":" + quote(d.addr) + ",\"rssi\":" + String(d.rssi) + "}");
        }
        send(*bleWaiter, "{\"ev\":\"ble.done\",\"count\":" + String(n) + "}");
      }
      bleWaiter = nullptr;
    }
  }

  if (uartOwner && Serial1.available()) {
    char buf[81]; int n = 0;
    while (n < 80 && Serial1.available()) buf[n++] = (char)Serial1.read();
    buf[n] = 0;
    send(*uartOwner, "{\"ev\":\"uart.data\",\"data\":" + quote(buf) + "}");
  }
}
#endif
