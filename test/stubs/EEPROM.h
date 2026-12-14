#pragma once
// EEPROM-Attrappe fuer Host-Tests von Settings: 1 KB im RAM.
#include "Arduino.h"
extern uint8_t eepromData[1024];
struct EEPROMClass {
    uint8_t read(int a) { return eepromData[a]; }
    void write(int a, uint8_t v) { eepromData[a] = v; }
};
extern EEPROMClass EEPROM;
