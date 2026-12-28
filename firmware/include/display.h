// Software framebuffer + drawing primitives (no heap, no libc).
#pragma once
#include <stdint.h>

static const int SCREEN_W = 240;
static const int SCREEN_H = 240;

struct Theme { const char* name; uint16_t bg, panel, accent, text, dim, good, bad; };
extern const Theme THEMES[];
extern const int THEME_COUNT;

enum Icon { IC_HOME, IC_CHIP, IC_PINS, IC_BUS, IC_WIFI, IC_BT, IC_IR, IC_BATT, IC_GEAR, IC_COUNT };

class Canvas {
public:
  uint16_t fb[SCREEN_W * SCREEN_H];
  int ox = 0;                                   // x offset for transitions
  void clear(uint16_t c);
  void rect(int x, int y, int w, int h, uint16_t c);
  void card(int x, int y, int w, int h, uint16_t c);   // rounded rectangle
  void text(int x, int y, const char* s, uint16_t c, int scale = 1);
  void textRight(int right, int y, const char* s, uint16_t c, int scale = 1);
  void textCenter(int y, const char* s, uint16_t c, int scale = 1);
  void icon(int x, int y, Icon i, uint16_t c, int scale = 2);
  static int textWidth(const char* s, int scale);
};

// Tiny fixed-size string builder (replaces String/sprintf).
struct Str {
  char b[48]; int n = 0;
  Str() { b[0] = 0; }
  Str& s(const char* t) { while (*t && n < 47) b[n++] = *t++; b[n] = 0; return *this; }
  Str& u(uint32_t v, int pad = 1) {
    char tmp[12]; int l = 0;
    do { tmp[l++] = char('0' + v % 10); v /= 10; } while (v);
    while (l < pad) tmp[l++] = '0';
    while (l && n < 47) b[n++] = tmp[--l];
    b[n] = 0; return *this;
  }
  Str& i(int v) { if (v < 0) { s("-"); v = -v; } return u((uint32_t)v); }
  Str& hex(uint32_t v, int digits = 2) {
    for (int d = digits - 1; d >= 0 && n < 47; d--) b[n++] = "0123456789ABCDEF"[(v >> (d * 4)) & 15];
    b[n] = 0; return *this;
  }
  operator const char*() const { return b; }
};
