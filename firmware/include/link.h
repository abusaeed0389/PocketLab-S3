// Remote control protocol: one JSON object per line over USB serial (UART port) or BLE.
#pragma once
#ifdef ARDUINO
void linkBegin();
void linkPoll();
#endif
