#ifdef ARDUINO
#include <Arduino.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <esp_random.h>
#include "config.h"
#include "radio.h"
#ifndef POCKETLAB_SIM
#define POCKETLAB_SIM 1
#endif
#if !POCKETLAB_SIM
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEScan.h>
#include <BLE2902.h>
#endif

static WifiNet nets[RADIO_MAX_NETS];
static int wifiResult = 0;
static bool wifiRunning = false;
static uint32_t wifiGen = 0, wifiStarted = 0;

static BleDev devices[RADIO_MAX_BLE];
static volatile int bleResult = 0;
static volatile bool bleScanning = false;
static volatile uint32_t bleGen = 0;
static char ownAddress[18] = "--";
static char pairPin[7] = "000000";
static bool advertising = false;

static const char* securityName(wifi_auth_mode_t m) {
  switch (m) {
    case WIFI_AUTH_OPEN: return "Open";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Ent";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "Secured";
  }
}

// ---------------- Wi-Fi ----------------
bool wifiScanBegin() {
  if (wifiRunning) return true;
  WiFi.scanDelete();
  // async, include hidden networks, passive (listen only)
  int r = WiFi.scanNetworks(true, true, true, 300);
  if (r == WIFI_SCAN_FAILED) { wifiResult = -2; wifiGen++; return false; }
  wifiRunning = true; wifiStarted = millis();
  return true;
}
int wifiScanState() { return wifiRunning ? -1 : wifiResult; }
const WifiNet& wifiScanAt(int i) { return nets[i]; }
uint32_t wifiScanGeneration() { return wifiGen; }

static void wifiCollect() {
  if (!wifiRunning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING && millis() - wifiStarted < 20000) return;
  wifiRunning = false; wifiGen++;
  if (n < 0) { wifiResult = -2; return; }
  int count = 0;
  for (int i = 0; i < n; i++) {          // keep the strongest, sorted
    int rssi = WiFi.RSSI(i), at = count;
    while (at > 0 && nets[at - 1].rssi < rssi) at--;
    if (at >= RADIO_MAX_NETS) continue;
    int last = count < RADIO_MAX_NETS ? count : RADIO_MAX_NETS - 1;
    for (int j = last; j > at; j--) nets[j] = nets[j - 1];
    WifiNet& w = nets[at];
    strlcpy(w.ssid, WiFi.SSID(i).c_str(), sizeof w.ssid);
    strlcpy(w.bssid, WiFi.BSSIDstr(i).c_str(), sizeof w.bssid);
    strlcpy(w.security, securityName(WiFi.encryptionType(i)), sizeof w.security);
    w.rssi = rssi; w.channel = WiFi.channel(i);
    w.secured = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    if (count < RADIO_MAX_NETS) count++;
  }
  wifiResult = count;
  WiFi.scanDelete();
}

// ---------------- BLE ----------------
#if !POCKETLAB_SIM
#define NUS_SERVICE "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_RX      "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_TX      "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

static BLEServer* server = nullptr;
static BLECharacteristic* txChar = nullptr;
static QueueHandle_t rxQueue = nullptr;
static volatile bool connected = false, restartAdvertising = false;

class ServerEvents : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { connected = true; }
  void onDisconnect(BLEServer*) override { connected = false; restartAdvertising = true; }
};
class RxEvents : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {   // runs on the BLE task: only queue
    std::string v = c->getValue();
    for (char ch : v) xQueueSend(rxQueue, &ch, 0);
  }
};

static void scanDone(BLEScanResults results) {
  int n = results.getCount(), count = 0;
  for (int i = 0; i < n && count < RADIO_MAX_BLE; i++) {
    BLEAdvertisedDevice d = results.getDevice(i);
    BleDev& o = devices[count++];
    strlcpy(o.name, d.haveName() ? d.getName().c_str() : "", sizeof o.name);
    strlcpy(o.addr, d.getAddress().toString().c_str(), sizeof o.addr);
    o.rssi = d.getRSSI();
  }
  bleResult = count; bleScanning = false; bleGen = bleGen + 1;
}
#endif

bool bleSupported() { return !POCKETLAB_SIM; }

bool bleScanBegin() {
#if POCKETLAB_SIM
  return false;
#else
  if (bleScanning) return true;
  BLEScan* scan = BLEDevice::getScan();
  scan->clearResults();
  scan->setActiveScan(true);             // asks advertisers for their name
  scan->setInterval(100);
  scan->setWindow(80);
  bleScanning = true;
  if (!scan->start(5, scanDone, false)) { bleScanning = false; bleResult = -2; bleGen = bleGen + 1; return false; }
  return true;
#endif
}
int bleScanState() { return bleScanning ? -1 : bleResult; }
const BleDev& bleScanAt(int i) { return devices[i]; }
uint32_t bleScanGeneration() { return bleGen; }

bool bleAdvertise(bool on) {
#if POCKETLAB_SIM
  (void)on; return false;
#else
  if (!server) return false;
  if (on) BLEDevice::startAdvertising(); else BLEDevice::stopAdvertising();
  advertising = on;
  return true;
#endif
}
bool bleIsAdvertising() { return advertising; }
const char* bleOwnAddress() { return ownAddress; }
const char* blePairPin() { return pairPin; }

bool bleClientConnected() {
#if POCKETLAB_SIM
  return false;
#else
  return connected;
#endif
}
bool bleReadByte(char& c) {
#if POCKETLAB_SIM
  (void)c; return false;
#else
  return rxQueue && xQueueReceive(rxQueue, &c, 0) == pdTRUE;
#endif
}
void bleSendLine(const String& line) {
#if !POCKETLAB_SIM
  if (!connected || !txChar) return;
  int mtu = server->getPeerMTU(server->getConnId());
  size_t chunk = mtu > 23 ? mtu - 3 : 20;
  String s = line + "\n";
  for (size_t at = 0; at < s.length(); at += chunk) {
    size_t n = min(chunk, s.length() - at);
    txChar->setValue((uint8_t*)s.c_str() + at, n);
    txChar->notify();
    delay(8);
  }
#else
  (void)line;
#endif
}

void radioBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();                     // never joins a network
  snprintf(pairPin, sizeof pairPin, "%06u", (unsigned)(esp_random() % 1000000));
#if !POCKETLAB_SIM
  uint8_t m[6]; esp_read_mac(m, ESP_MAC_BT);
  snprintf(ownAddress, sizeof ownAddress, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  rxQueue = xQueueCreate(1024, 1);
  BLEDevice::init(DEVICE_NAME);
  BLEDevice::setMTU(247);
  server = BLEDevice::createServer();
  server->setCallbacks(new ServerEvents());
  BLEService* service = server->createService(NUS_SERVICE);
  txChar = service->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
  txChar->addDescriptor(new BLE2902());
  BLECharacteristic* rx = service->createCharacteristic(
      NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new RxEvents());
  service->start();
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(NUS_SERVICE);
  adv->setScanResponse(true);            // name travels in the scan response
#endif
}

void radioPoll() {
  wifiCollect();
#if !POCKETLAB_SIM
  if (restartAdvertising) { restartAdvertising = false; if (advertising) BLEDevice::startAdvertising(); }
#endif
}
#endif
