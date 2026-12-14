// Checks the LED strip mapping of one clock model (build with -DCLOCK_MODEL=350 or 345):
// every letter, corner and the alarm LED must hit a different strip LED 0-114.
#include <cstdio>
#include "Arduino.h"
#include "../src/display/LedMap.h"

int main() {
    int hits[115] = {0};
    int bad = 0;
    for (byte x = 0; x < 11; x++) {
        for (byte y = 0; y < 10; y++) {
            byte led = ledMapStrip(ledMapXY(x, y));
            if (led < 115) hits[led]++; else bad++;
        }
    }
    for (byte n = 110; n < 115; n++) {
        byte led = ledMapStrip(n);
        if (led < 115) hits[led]++; else bad++;
    }
    for (int i = 0; i < 115; i++) {
        if (hits[i] != 1) { printf("strip LED %d used %d times\n", i, hits[i]); bad++; }
    }
    // the strip starts with a corner LED; the top left letter is the next LED
    if (ledMapStrip(ledMapXY(0, 0)) != 1) { printf("top left letter is not strip LED 1\n"); bad++; }
    if (ledMapStrip(115) != 255) { printf("unknown pixel number not ignored\n"); bad++; }
    printf("LED map CLOCK_MODEL %d: %s\n", CLOCK_MODEL, bad ? "FEHLER" : "ok");
    return bad ? 1 : 0;
}
