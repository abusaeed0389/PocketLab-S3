// GPIO learning lab: digital out, PWM, digital in, analog in.
#include "app.h"

void drawGpio(App& a) {
  a.header("GPIO Lab");
  const Theme& t = a.th();
  a.row(32, "OUTPUT  GPIO42", a.gpioOut ? "HIGH" : "LOW", a.gpioSel == 0);
  a.row(64, "PWM     GPIO42", Str().i(a.gpioPwm).s("%"), a.gpioSel == 1, a.gpioEdit);
  a.row(96, "INPUT   GPIO47", a.hw->labRead() ? "HIGH" : "LOW", false);
  int raw = a.hw->labAnalog();
  a.row(128, "ANALOG  GPIO2", Str().i(raw), false);
  a.gfx.rect(16, 162, 208, 8, t.panel);
  a.gfx.rect(16, 162, 208 * raw / 4095, 8, t.accent);
  a.gfx.textCenter(174, Str().s("= ").i(raw * 3300 / 4095).s(" mV (approx)"), t.dim);
  a.gfx.text(12, 192, a.gpioSel == 0 ? "OK drives the pin HIGH or LOW." : "PWM = fast on/off switching.", t.text);
  a.gfx.text(12, 206, "3.3 V only. Never wire 5 V in.", t.bad);
  a.footer(a.gpioEdit ? "<> change   OK done" : "OK select   < back");
}

void keyGpio(App& a, Key k) {
  if (a.gpioEdit) {
    if (k == K_LEFT || k == K_DOWN) a.gpioPwm -= 10;
    if (k == K_RIGHT || k == K_UP) a.gpioPwm += 10;
    if (a.gpioPwm < 0) a.gpioPwm = 0;
    if (a.gpioPwm > 100) a.gpioPwm = 100;
    a.hw->labPwm(a.gpioPwm);
    if (k == K_OK) a.gpioEdit = false;
    return;
  }
  if (k == K_UP || k == K_DOWN) a.gpioSel ^= 1;
  if (k == K_OK) {
    if (a.gpioSel == 0) { a.gpioOut = !a.gpioOut; a.hw->labWrite(a.gpioOut); }
    else { a.gpioEdit = true; a.hw->labPwm(a.gpioPwm); }
  }
  if (k == K_LEFT) { a.gpioOut = false; a.hw->labWrite(false); a.go(SC_MENU, false); }
}
