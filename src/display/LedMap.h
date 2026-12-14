/**
   LedMap
   Where each LED of the clock sits in the NeoPixel strip, for both clock models (CLOCK_MODEL).

   Pixel numbers: 0-109 letters, 110-113 corner LEDs, 114 alarm LED.
   CLT 3-50: strip runs row by row (11 per row) in a snake: corner, row 0, corner, rows 1-8,
             corner, row 9, corner, alarm LED.
   CLT 3-45: strip runs column by column (10 per column) in a snake: corner, column 0, corner,
             columns 1-9, corner, column 10, corner, alarm LED.
*/
#ifndef LEDMAP_H
#define LEDMAP_H

#include "../../Configuration.h"

// Pixel number of the letter in column x (0-10) and row y (0-9).
static inline byte ledMapXY(byte x, byte y) {
#if CLOCK_MODEL == 345
  return y + (x * 10);
#else
  return x + (y * 11);
#endif
}

// Position in the strip of a pixel number; 255 (outside the strip) for an unknown number.
static inline byte ledMapStrip(byte num) {
#if CLOCK_MODEL == 345
  static const byte extra[] = {0, 102, 113, 11, 114};
  if (num >= 110) {
    return (num < 115) ? extra[num - 110] : 255;
  }
  byte led = ((num / 10) % 2 == 0) ? num : ((num / 10) * 10) + 9 - (num % 10);
  return led + ((led < 10) ? 1 : (led < 100) ? 2 : 3);
#else
  static const byte extra[] = {113, 0, 12, 101, 114};
  if (num >= 110) {
    return (num < 115) ? extra[num - 110] : 255;
  }
  byte led = ((num / 11) % 2 == 0) ? num : num + 10 - 2 * (num % 11);
  return led + ((led < 11) ? 1 : (led < 99) ? 2 : 3);
#endif
}

#endif
