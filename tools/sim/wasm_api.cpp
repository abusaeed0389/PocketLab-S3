// WebAssembly entry points used by prototype/index.html.
#include "sim_platform.h"
static SimPlatform sim;
static App app;
#define API(n) __attribute__((export_name(#n))) extern "C"
extern "C" void* memset(void* d, int c, unsigned long n) { volatile char* p = (char*)d; while (n--) *p++ = (char)c; return d; }
extern "C" void* memcpy(void* d, const void* s, unsigned long n) { volatile char* p = (char*)d; const char* q = (const char*)s; while (n--) *p++ = *q++; return d; }
extern "C" void __cxa_pure_virtual() { __builtin_trap(); }
extern "C" void __wasm_call_ctors();

API(init) void init(int bright, int theme, int sound, int led, int color) {
  __wasm_call_ctors();
  sim.st.saved = Settings{(uint8_t)bright, (uint8_t)theme, sound != 0, led != 0, (uint8_t)color};
  sim.st.hasSaved = true;
  sim.st.hardware = false; sim.st.battery = false;   // no made-up readings
  app.begin(&sim);
}
API(tick) void tick(uint32_t now, uint32_t buttons) { sim.st.now = now; sim.st.btn = (uint8_t)buttons; app.tick(); }
API(framebuffer) uint16_t* framebuffer() { return app.gfx.fb; }
// outputs
API(brightness) int brightness() { return sim.st.bright; }
API(led) int led() { return (sim.st.r << 16) | (sim.st.g << 8) | sim.st.b; }
API(tone_hz) int toneHz() { return sim.st.now < sim.st.toneUntil ? sim.st.toneHz : 0; }
API(lab_out) int labOut() { return sim.st.out; }
API(ir_sent) int irSent() { int v = sim.st.irSentCmd; sim.st.irSentCmd = -1; return v; }
API(setting) int setting(int i) { const Settings& s = sim.st.saved; int v[5] = {s.brightness, s.theme, s.sound, s.led, s.ledColor}; return v[i]; }
// virtual inputs
API(set_lab_in) void setIn(int v) { sim.st.in = v != 0; }
API(set_analog) void setAnalog(int v) { sim.st.analog = v; }
API(set_battery_mv) void setBatt(int v) { sim.st.battMv = v; }
API(set_i2c) void setI2c(int v) { sim.st.i2cPresent = v != 0; }
API(set_wifi_fail) void setWf(int v) { sim.st.wifiFail = v != 0; }
API(ir_receive) void irRx(int address, int command) {
  Str p; p.s("NEC"); for (int i = 0; i < 4; i++) sim.st.ir.protocol[i] = p.b[i];
  sim.st.ir.address = (uint16_t)address; sim.st.ir.command = (uint8_t)command; sim.st.irPending = true;
}
