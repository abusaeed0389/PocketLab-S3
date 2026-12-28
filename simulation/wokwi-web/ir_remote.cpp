// IR remote for your own devices: sends the fixed codes listed in config.h.
// The receiver only DISPLAYS codes; nothing is recorded or replayed.
#include "app.h"

void tickIr(App& a) {
  IrEvent e;
  if (a.screen == SC_IR && a.hw->irReceive(e)) { a.irLast = e; a.irHasRx = true; }
}

void drawIr(App& a) {
  a.header("IR Remote");
  const Theme& t = a.th();
  for (int i = 0; i < 4; i++) {
    int n = (a.irSel < 4 ? 0 : a.irSel - 3) + i;
    a.row(32 + i * 32, IR_KEYS[n].name, Str().s("0x").hex(IR_KEYS[n].command), n == a.irSel);
  }
  bool sending = a.irSentAt && a.hw->millisNow() - a.irSentAt < 700;
  a.gfx.textCenter(166, sending ? "Sent." : "Only control devices you own.", sending ? t.good : t.dim);
  a.gfx.card(8, 178, 224, 40, t.panel);
  a.gfx.text(16, 184, "Receiver (read only)", t.dim);
  if (a.irHasRx) a.gfx.text(16, 200, Str().s(a.irLast.protocol).s(" addr 0x").hex(a.irLast.address, 4).s(" cmd 0x").hex(a.irLast.command), t.text);
  else a.gfx.text(16, 200, "waiting for a remote...", t.text);
  a.footer("^v pick  OK send  < back");
}

void keyIr(App& a, Key k) {
  if (k == K_UP)   a.irSel = (a.irSel + IR_KEY_COUNT - 1) % IR_KEY_COUNT;
  if (k == K_DOWN) a.irSel = (a.irSel + 1) % IR_KEY_COUNT;
  if (k == K_OK) { a.hw->irSend(IR_KEYS[a.irSel].address, IR_KEYS[a.irSel].command); a.irSentAt = a.hw->millisNow(); }
  if (k == K_LEFT) a.go(SC_MENU, false);
}
