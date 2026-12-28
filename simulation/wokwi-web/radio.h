// Real ESP32-S3 radios: passive Wi-Fi scan, BLE scan and a BLE UART service.
// Results are cached so the device screen and the remote link can both read them.
#pragma once
#ifdef ARDUINO
#include <Arduino.h>
#include "platform.h"

static const int RADIO_MAX_NETS = 32;
static const int RADIO_MAX_BLE = 32;

void radioBegin();
void radioPoll();                        // call from loop()

bool wifiScanBegin();                    // true if a scan is running
int  wifiScanState();                    // -1 running, -2 failed, otherwise result count
const WifiNet& wifiScanAt(int i);
uint32_t wifiScanGeneration();           // increases when a scan finishes or fails

bool bleSupported();                     // false in the Wokwi build
bool bleScanBegin();
int  bleScanState();
const BleDev& bleScanAt(int i);
uint32_t bleScanGeneration();

bool bleAdvertise(bool on);
bool bleIsAdvertising();
const char* bleOwnAddress();
const char* blePairPin();                // 6 digits, new on every boot
bool bleClientConnected();
bool bleReadByte(char& c);               // bytes written by the connected client
void bleSendLine(const String& line);    // notifies the client, chunked to its MTU
#endif
