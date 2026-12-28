#ifdef ARDUINO
#include <Arduino.h>
#include "app.h"
#include "hal_esp32.h"
#include "link.h"
#include "radio.h"

static App app;   // static: the 115 KB framebuffer must not live on the stack

void setup() { Platform* p = startPlatform(); linkBegin(); app.begin(p); }
void loop()  { radioPoll(); linkPoll(); app.tick(); delay(1); }   // 1 ms yield for the RTOS
#endif
