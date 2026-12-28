// Non-blocking I2C scan: a few addresses per tick.
#include "app.h"

static const char* hint(uint8_t a) {
  if (a == 0x3C || a == 0x3D) return "OLED display?";
  if (a == 0x68 || a == 0x69) return "RTC or IMU?";
  if (a == 0x76 || a == 0x77) return "BMP/BME sensor?";
  if (a >= 0x20 && a <= 0x27) return "I/O expander?";
  if (a >= 0x50 && a <= 0x57) return "EEPROM?";
  return "unknown part";
}

void tickI2c(App& a) {
  if (!a.i2cRunning) return;
  for (int n = 0; n < 2 && a.i2cAddr <= 0x77; n++, a.i2cAddr++)
    if (a.hw->i2cProbe(uint8_t(a.i2cAddr)) && a.i2cCount < MAX_I2C) a.i2cFound[a.i2cCount++] = uint8_t(a.i2cAddr);
  if (a.i2cAddr > 0x77) { a.i2cRunning = false; a.i2cDone = true; a.beep(1800, 60); }
}

void drawI2c(App& a) {
  a.header("I2C Scanner");
  const Theme& t = a.th();
  a.gfx.text(12, 34, "SDA GPIO13   SCL GPIO14", t.dim);
  a.gfx.rect(12, 50, 216, 8, t.panel);
  int p = a.i2cDone ? 216 : (a.i2cAddr - 8) * 216 / 112;
  a.gfx.rect(12, 50, p, 8, t.accent);
  for (int i = 0; i < a.i2cCount && i < 5; i++) {
    a.gfx.card(8, 66 + i * 31, 224, 28, t.panel);
    a.gfx.text(16, 73 + i * 31, Str().s("0x").hex(a.i2cFound[i]), t.accent, 2);
    a.gfx.textRight(224, 76 + i * 31, hint(a.i2cFound[i]), t.text);
  }
  if (!a.hw->hasHardware()) { a.errorBox(90, "Needs a real ESP32-S3.", "No I2C bus in the simulator."); a.footer("< back"); return; }
  if (a.i2cDone && !a.i2cCount) a.errorBox(80, "No I2C devices found.", "Check VCC, GND, SDA and SCL.");
  if (!a.i2cDone && !a.i2cRunning) a.gfx.textCenter(110, "Press OK to scan", t.text, 2);
  a.footer(a.i2cRunning ? "scanning..." : "OK scan   < back");
}

void keyI2c(App& a, Key k) {
  if (k == K_OK && !a.i2cRunning && a.hw->hasHardware()) { a.i2cRunning = true; a.i2cDone = false; a.i2cAddr = 8; a.i2cCount = 0; }
  if (k == K_LEFT) { a.i2cRunning = false; a.go(SC_MENU, false); }
}
