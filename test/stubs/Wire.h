#pragma once
// Wire-Attrappe fuer Host-Tests von MyRTC: liefert die Register aus wireRegs.
#include "Arduino.h"
extern uint8_t wireRegs[7];
extern bool wireChanging; // jede Lesung liefert andere Sekunden
extern uint8_t wireWritten[8];
struct TwoWire {
    int pos = 0, n = 0, w = 0, reads = 0;
    void begin() {}
    void beginTransmission(int) { w = 0; }
    size_t write(uint8_t b) { if (w < 8) wireWritten[w++] = b; return 1; }
    uint8_t endTransmission(bool = true) { return 0; }
    uint8_t requestFrom(uint8_t, uint8_t c) { pos = 0; n = c; reads++; return c; }
    int available() { return n - pos; }
    int read() { uint8_t v = wireRegs[pos]; if (pos == 0 && wireChanging) v = (uint8_t)(reads % 10); pos++; return v; }
};
extern TwoWire Wire;
