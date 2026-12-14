#pragma once
// Minimale Arduino-Nachbildung fuer Host-Tests (kein AVR, kein Timer1: Decoder nutzt micros()).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
using byte = uint8_t;
using word = uint16_t;
using boolean = bool;
enum { LOW=0, HIGH=1, INPUT=0, OUTPUT=1 };
#define min(a,b) ((a)<(b)?(a):(b))
inline void pinMode(int,int) {}
inline void digitalWrite(int,int) {}
extern unsigned long nowUs;
extern bool level;
inline int digitalRead(int) { return level; }
inline unsigned long micros() { return nowUs; }
inline unsigned long millis() { return nowUs/1000; }
extern int analogValue;
inline int analogRead(int) { return analogValue; }
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
#define PROGMEM
