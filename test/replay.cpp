// Host-Test fuer MyDCF77 (V 2.0), DCF77Helper und TimeStamp. Kein AVR, kein Timer1.
// Build (VS Developer Console, im Projektordner):
//   sh test/run_tests.sh  (g++, Linux/WSL)
#include "../src/time/DCF77Helper.h"
#include "../src/time/MyRTC.h"
#include "../src/input/LDR.h"
#include "../src/core/Settings.h"
#include "../src/display/Renderer.h"
#include <EEPROM.h>
#include <Wire.h>
TwoWire Wire;
uint8_t wireRegs[7];
bool wireChanging = false;
uint8_t wireWritten[8];
unsigned long nowUs;
bool level;
int analogValue;
uint8_t eepromData[1024];
EEPROMClass EEPROM;
static int failures = 0;
static int gJumpFrom = 1000;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok:   %s\n", msg); } while (0)

struct Frame { int min, hour, day, dow, month, year; bool summer; int bcdOverride; };

static void encode(const Frame& f, bool b[59]) {
    memset(b, 0, 59);
    auto field = [&](int pos, int n, int v) { int raw = v / 10 * 16 + v % 10; for (int i = 0; i < n; i++) b[pos + i] = (raw >> i) & 1; };
    b[17] = f.summer; b[18] = !f.summer; b[20] = true;
    field(21, 7, f.min); field(29, 6, f.hour); field(36, 6, f.day); field(42, 3, f.dow); field(45, 5, f.month); field(50, 8, f.year);
    if (f.bcdOverride) { b[21] = b[22] = 0; b[23] = b[24] = 1; } // Minuten-Einer = 1100 (ungueltig)
    for (int i = 21; i < 28; i++) b[28] ^= b[i];
    for (int i = 29; i < 35; i++) b[35] ^= b[i];
    for (int i = 36; i < 58; i++) b[58] ^= b[i];
}

enum Noise { CLEAN, PWM, GLITCHES, LONG_ONES, MISSING_58, SHORT_ONES };

struct Result { int hits; int lastMin; long lastAtMs; int quality; };

// Simuliert 'minutes' Minuten ab Minute 0 (Start mitten in Minute 0 bei startMs).
// Frame k (gesendet waehrend Minute k) kodiert die Zeit am Ende der Minute k: 12:(34+k).
static Result run(Noise noise, int minutes, Frame base, DCF77Helper* helper = nullptr, int* helperOk = nullptr, int startMs = 30000) {
    MyDCF77 rx(9, 8);
    nowUs = (unsigned long)startMs * 1000UL;
    rx.begin();
    Result r = {0, -1, -1, 0};
    bool bits[59];
    unsigned int rng = 12345;
    for (unsigned long us = (unsigned long)startMs * 1000UL; us < (unsigned long)minutes * 60000000UL + 500000UL; us += 50) {
        nowUs = us;
        long ms = (long)(us / 1000);
        int minute = ms / 60000, sec = (ms / 1000) % 60, inSec = ms % 1000;
        Frame f = base; f.min = base.min + minute + (minute >= gJumpFrom ? 1 : 0); encode(f, bits);
        bool pulse = false;
        if (sec < 59) {
            int w = bits[sec] ? 200 : 100;
            if (noise == LONG_ONES && bits[sec]) w = 170;
            if (noise == SHORT_ONES) w = bits[sec] ? 180 : 70;
            if (noise == MISSING_58 && sec == 58) w = 0;
            pulse = inSec < w;
        }
        if (noise == PWM) {
            // Stoerspitzen einer gedimmten LED: 0,9 ms Periode, 0,25 ms Stoerung (28 % Tastgrad),
            // in der Pause als falsches HIGH, im Puls als Aussetzer.
            if ((us % 900) < 250) pulse = !pulse;
        }
        if (noise == GLITCHES) {
            // je Sekunde einige zufaellige Stoerungen von 3..12 ms
            static long glitchEnd = -1;
            if (us % 1000 == 0) { rng = rng * 1103515245u + 12345u; if ((rng >> 16) % 300 == 0) glitchEnd = ms + 3 + (rng >> 8) % 10; }
            if (ms < glitchEnd) pulse = !pulse;
        }
        level = pulse;
        if (rx.poll(false)) {
            r.hits++; r.lastMin = rx.getMinutes(); r.lastAtMs = ms;
            if (helper) { helper->addSample(&rx); if (helper->samplesOk()) (*helperOk)++; }
        }
    }
    r.quality = rx.getQuality();
    return r;
}

int main() {
    Frame base = {34, 12, 14, 1, 12, 26, false, 0}; // Montag 14.12.2026 12:34 MEZ

    Result r = run(CLEAN, 4, base);
    printf("clean: hits=%d last=12:%02d at %ld ms q=%d\n", r.hits, r.lastMin, r.lastAtMs, r.quality);
    CHECK(r.hits == 3, "clean: 3 Telegramme in 4 Minuten (erste Minute unvollstaendig)");
    CHECK(r.lastMin == 37 && r.lastAtMs >= 240000 && r.lastAtMs < 240300, "clean: 12:37 kurz nach der Minutenmarke 240 s");
    CHECK(r.quality >= 95, "clean: Qualitaet >= 95 %");

    r = run(PWM, 4, base);
    printf("pwm: hits=%d q=%d\n", r.hits, r.quality);
    CHECK(r.hits == 3 && r.lastMin == 37, "LED-PWM-Stoerung 28 %: alle Telegramme dekodiert");

    r = run(GLITCHES, 6, base);
    printf("glitches: hits=%d q=%d\n", r.hits, r.quality);
    CHECK(r.hits >= 3, "zufaellige Stoerungen 3-12 ms: mindestens 3 von 5 Telegrammen");

    r = run(LONG_ONES, 3, base);
    CHECK(r.hits == 2, "1-Bits nur 170 ms lang: dekodiert (Schwelle 150 ms)");

    r = run(SHORT_ONES, 3, base);
    CHECK(r.hits == 2, "Pulse 70/180 ms: dekodiert");

    r = run(MISSING_58, 3, base);
    CHECK(r.hits == 0, "fehlender Puls bei Bit 58: kein Telegramm");

    Frame bad = base; bad.day = 31; bad.month = 4; bad.dow = 4; // 31. April
    CHECK(run(CLEAN, 3, bad).hits == 0, "31. April: verworfen");
    bad = base; bad.dow = 2; // 14.12.2026 ist Montag
    CHECK(run(CLEAN, 3, bad).hits == 0, "falscher Wochentag: verworfen");
    bad = base; bad.bcdOverride = 1;
    CHECK(run(CLEAN, 3, bad).hits == 0, "ungueltige BCD-Ziffer: verworfen");

    // Helper: 3 echte aufeinanderfolgende Telegramme -> ok ab dem dritten
    DCF77Helper helper; int ok = 0;
    run(CLEAN, 5, base, &helper, &ok);
    CHECK(ok == 2, "Helper: ok beim 3. und 4. Telegramm");

    // Helper: ab Minute 3 sendet der "Sender" eine Minute zu viel (35, 36, 38, 39, 40 bei je 60 s)
    gJumpFrom = 3; ok = 0;
    DCF77Helper helper2;
    run(CLEAN, 6, base, &helper2, &ok);
    gJumpFrom = 1000;
    CHECK(ok == 1, "Helper: Sprung im Funktelegramm wird erst nach 3 neuen konsistenten Telegrammen akzeptiert");

    // TimeStamp: Monatswechsel 2026 (kein Schaltjahr) und 2024 (Schaltjahr)
    TimeStamp feb(59, 23, 28, 6, 2, 26), mar(0, 0, 1, 7, 3, 26);
    CHECK(mar.getMinutesOfCentury() - feb.getMinutesOfCentury() == 1, "28.02.2026 23:59 -> 01.03.2026 00:00 = 1 min");
    TimeStamp feb24(59, 23, 29, 4, 2, 24), mar24(0, 0, 1, 5, 3, 24);
    CHECK(mar24.getMinutesOfCentury() - feb24.getMinutesOfCentury() == 1, "29.02.2024 23:59 -> 01.03.2024 00:00 = 1 min");
    TimeStamp y99(0, 0, 1, 1, 1, 99);
    CHECK(y99.getMinutesOfCentury() > 50000000UL, "Jahr 2099 ohne 16-Bit-Ueberlauf");

    // Nachtfenster [from, to)
    CHECK(TimeStamp::inRange(180, 180, 270) && !TimeStamp::inRange(270, 180, 270), "Nachtfenster 3:00-4:30: Beginn drin, Ende draussen");
    CHECK(TimeStamp::inRange(1380, 1320, 360) && TimeStamp::inRange(0, 1320, 360) && !TimeStamp::inRange(720, 1320, 360), "Nachtfenster 22:00-6:00 ueber Mitternacht");
    CHECK(!TimeStamp::inRange(0, 0, 0) && !TimeStamp::inRange(600, 600, 600), "gleiche Zeiten: Nachtabschaltung aus");
    CHECK(TimeStamp::inRange(0, 0, 360) && !TimeStamp::inRange(1439, 0, 360), "Abschaltung um 00:00 funktioniert");

    // RTC lesen: Register sind BCD, 14.12.2026 12:34:56, Montag
    {
        MyRTC rtc(0x68, 4);
        uint8_t ok[7] = {0x56, 0x34, 0x12, 0x01, 0x14, 0x12, 0x26};
        memcpy(wireRegs, ok, 7); wireChanging = false;
        CHECK(rtc.readTime() == RTC_OK && rtc.getHours() == 12 && rtc.getMinutes() == 34 && rtc.getSeconds() == 56 && rtc.getYear() == 26,
              "RTC: gueltige Register werden uebernommen");
        memcpy(wireRegs, ok, 7); wireRegs[3] = 0x00;
        CHECK(rtc.readTime() == RTC_OK, "RTC: Wochentag 0 (Sonntag anderer Software) ist gueltig");
        memcpy(wireRegs, ok, 7); wireRegs[0] = 0x80 | 0x56;
        CHECK(rtc.readTime() == RTC_INVALID, "RTC: Clock-Halt-Bit gesetzt -> ungueltig");
        memcpy(wireRegs, ok, 7); wireRegs[2] = 0x40 | 0x12;
        CHECK(rtc.readTime() == RTC_INVALID, "RTC: 12h-Modus -> ungueltig");
        memcpy(wireRegs, ok, 7); wireRegs[4] = 0x3A;
        CHECK(rtc.readTime() == RTC_INVALID, "RTC: Datum mit ungueltiger BCD-Ziffer -> ungueltig");
        memcpy(wireRegs, ok, 7); wireRegs[1] = 0x59;
        wireChanging = true;
        CHECK(rtc.readTime() == RTC_BUS_ERROR && rtc.getMinutes() == 34, "RTC: wechselnde Lesungen -> Fehler, alte Werte bleiben");
        wireChanging = false;
    }

    {
        // Lichtsensor: eine einzelne Extremmessung (Taschenlampe) darf die Skala nicht dauerhaft verbiegen.
        LDR ldr(0, false);
        nowUs = 0;
        analogValue = 200; ldr.value();
        analogValue = 700; byte day = ldr.value();
        analogValue = 1020; ldr.value();
        analogValue = 700; byte afterFlash = ldr.value();
        CHECK(day == 100 && afterFlash < 70, "LDR: nach Taschenlampe ist Tageslicht zunaechst zu dunkel");
        for (int d = 0; d < 2; d++) {   // zwei Tage: 16 h hell, 8 h dunkel
            for (int m = 0; m < 24 * 60; m++) {
                nowUs += 60000000UL;
                analogValue = (m < 16 * 60) ? 700 : 200;
                ldr.value();
            }
        }
        analogValue = 700;
        CHECK(ldr.value() == 100, "LDR: nach zwei Tagen gibt Tageslicht wieder 100 %");
        analogValue = 200;
        CHECK(ldr.value() == LDR_MIN_PERCENT, "LDR: Dunkelheit gibt weiterhin die Mindesthelligkeit");
    }

    {
        // Einstellungen: kaputter oder fremder EEPROM-Inhalt darf nur Defaults ergeben.
        memset(eepromData, 0xFF, sizeof(eepromData));
        Settings empty;
        CHECK(empty.getLanguage() == 0 && empty.getBrightness() == 75 && empty.getColor() == color_white &&
              empty.getNightModeTime(false)->getHours() == 3, "Settings: leeres EEPROM -> Defaults");

        // gueltige Kennung, aber jeder Wert ausserhalb seines Bereichs
        const uint8_t bad[18] = {0xCA, 7, 200, 2, 2, 0, 2, 2, 100, 9, 250, 9, 60, 24, 99, 99, 100, 11};
        memcpy(eepromData, bad, sizeof(bad));
        Settings broken;
        CHECK(broken.getLanguage() == 0 && broken.getRenderCornersCw() && broken.getUseLdr() &&
              broken.getBrightness() == 75 && !broken.getEnableAlarm() && !broken.getDcfSignalIsInverted() &&
              broken.getTimeShift() == 0 && broken.getTransitionMode() == Settings::TRANSITION_MODE_NORMAL &&
              broken.getColor() == color_white && broken.getNightModeTime(false)->getHours() == 3 &&
              broken.getNightModeTime(true)->getMinutes() == 30 && broken.getJumpToNormalTimeout() == 5 &&
              broken.getColorChangeRate() == 0, "Settings: Werte ausserhalb des Bereichs -> Defaults");

        // gespeicherte Werte kommen unveraendert zurueck
        broken.setLanguage(LANGUAGE_COUNT - 1);
        broken.setBrightness(40);
        broken.setColor(color_max);
        broken.setTimeShift(-13);
        broken.getNightModeTime(true)->set(45, 6, 0, 0, 0, 0);
        broken.saveToEEPROM();
        Settings loaded;
        CHECK(loaded.getLanguage() == LANGUAGE_COUNT - 1 && loaded.getBrightness() == 40 &&
              loaded.getColor() == color_max && loaded.getTimeShift() == -13 &&
              loaded.getNightModeTime(true)->getHours() == 6 && loaded.getNightModeTime(true)->getMinutes() == 45,
              "Settings: Speichern und Laden ergibt dieselben Werte");
    }

    printf("\n%s (%d Fehler)\n", failures ? "FEHLGESCHLAGEN" : "ALLE TESTS OK", failures);
    return failures ? 1 : 0;
}
