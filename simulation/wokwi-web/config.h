// PocketLab S3 - the one file to edit for pins, names and IR codes.
#pragma once
#include <stdint.h>

#define DEVICE_NAME "PocketLab-S3"
#define FW_VERSION  "2.0.0"

#ifndef BOARD_REV
#define BOARD_REV 11
#endif
// ---- Display (SPI) ----
#define PIN_TFT_SCK   12
#define PIN_TFT_MOSI  11
#define PIN_TFT_CS    10
#define PIN_TFT_DC     9
#define PIN_TFT_RST    8
#define PIN_TFT_BL     7
// ---- 5-way navigation (to GND, internal pull-ups) ----
#define PIN_BTN_UP     4
#define PIN_BTN_DOWN   5
#define PIN_BTN_LEFT   6
#define PIN_BTN_RIGHT 15
#define PIN_BTN_OK    16
// DevKitC-1 v1.1: on-board RGB is on GPIO38, so Back uses 48.
// v1.0: RGB is on 48, so set BOARD_REV 10 and Back uses 38.
#if BOARD_REV == 10
#define PIN_BTN_BACK  38
#else
#define PIN_BTN_BACK  48
#endif
#define TFT_ROTATION   1   // display mounted sideways; try 3 if upside down
// ---- I2C lab bus ----
#define PIN_I2C_SDA   13
#define PIN_I2C_SCL   14
// ---- Outputs / IR ----
#define PIN_BUZZER    17
#define PIN_IR_TX     18
#define PIN_IR_RX     21
#define PIN_RGB_R     39   // external common-cathode RGB LED
#define PIN_RGB_G     40
#define PIN_RGB_B     41
// ---- GPIO learning lab ----
#define PIN_LAB_OUT   42
#define PIN_LAB_IN    47
#define PIN_LAB_ADC    2   // ADC1 (ADC2 clashes with Wi-Fi)
// ---- Battery sense (optional) ----
#define PIN_BATT_ADC   1   // ADC1
#ifndef BATTERY_FITTED
#define BATTERY_FITTED 0   // 1 only after wiring a divider, see docs/wiring.md
#endif
#if BATTERY_FITTED && !POCKETLAB_SIM
#error "Battery is disabled until the enclosure has a battery bay."
#endif
#define BATT_DIVIDER   2.0f // (R1+R2)/R2
#define BATT_EMPTY_MV  3300
#define BATT_FULL_MV   4200

// ---- IR remote: NEC codes for YOUR OWN devices. Replace the examples. ----
struct IrKey { const char* name; uint16_t address; uint8_t command; };
static const IrKey IR_KEYS[] = {
  {"Power",   0x00, 0x45},
  {"Vol +",   0x00, 0x46},
  {"Vol -",   0x00, 0x15},
  {"Mute",    0x00, 0x47},
  {"Input",   0x00, 0x44},
};
static const int IR_KEY_COUNT = sizeof(IR_KEYS) / sizeof(IR_KEYS[0]);
