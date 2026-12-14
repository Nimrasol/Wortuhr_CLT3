#pragma once
// Stub nur fuer den Compile-Check (echte Bibliothek fehlt hier). show() ~ echte Groesse nicht enthalten.
#include <Arduino.h>
#define NEO_GRBW 0xC6
#define NEO_KHZ800 0x0000
class Adafruit_NeoPixel { public:
  Adafruit_NeoPixel(uint16_t n, uint8_t p, uint16_t t) : num(n), pin(p) { (void)t; px = (uint8_t*)malloc(n * 4); }
  void begin() { pinMode(pin, OUTPUT); }
  void show() { for (uint16_t i = 0; i < num * 4; i++) PORTB = px[i]; }
  void clear() { memset(px, 0, num * 4); }
  void setPixelColor(uint16_t n, uint32_t c) { if (n < num) { px[n*4]=c>>16; px[n*4+1]=c>>8; px[n*4+2]=c; px[n*4+3]=c>>24; } }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return ((uint32_t)r << 16) | ((uint16_t)g << 8) | b; }
  uint16_t num; uint8_t pin; uint8_t* px; };
