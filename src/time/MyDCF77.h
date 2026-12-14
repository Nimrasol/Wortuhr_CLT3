/**
 * MyDCF77
 * Klasse fuer die Auswertung des DCF77-Zeitsignals.
 *
 * V 2.0 (2026): Decoder neu geschrieben.
 *   - Flankenbasiert: Pulsbreite (100/200 ms) und Pulsabstand (1 s, 2 s an der
 *     Minutenmarke) werden gemessen statt Abtastwerte statistisch zu zaehlen.
 *   - Entstoerung durch Mehrheitsentscheid in einem gleitenden Fenster (MYDCF77_FILTER_MS).
 *   - Zeitbasis optional Timer1, der auch waehrend NeoPixel show() weiterlaeuft.
 *   - Ein Telegramm gilt nur mit exakt 59 Bits zwischen zwei Minutenmarken.
 *   - Pruefung von Paritaet, BCD-Ziffern, Wertebereichen, Monatslaenge und Wochentag.
 *   - Empfangsqualitaet 0..100 % fuer die Anzeige im Menue.
 *
 * @mc       Arduino/RBBB
 * @autor    Andreas Mueller, Christian Aschoff (Vorlagen)
 */
#ifndef MYDCF77_H
#define MYDCF77_H

#include "Arduino.h"
#include "../../Configuration.h"
#include "TimeStamp.h"

class MyDCF77 : public TimeStamp {

public:
    MyDCF77(byte signalPin, byte statusLedPin);

    // Zeitbasis starten, erst in setup() aufrufen (nach der Timer-Initialisierung des Cores).
    void begin();
    // Decoderzustand verwerfen (z.B. nach Umschalten der Polaritaet).
    void reset();

    void statusLed(boolean on);

    // Rohsignal des Empfaengers.
    boolean signal(boolean signalIsInverted);
    // Entstoertes Signal.
    boolean filteredSignal();

    // So oft wie moeglich aufrufen. TRUE genau einmal an der Minutenmarke nach einem gueltigen Telegramm.
    boolean poll(boolean signalIsInverted);

    // Empfangsqualitaet in Prozent (gleitend; Abzug fuer falsche Abstaende, Stoerpulse und Bitfehler).
    byte getQuality();
    // Wurde in den letzten 3 Minuten ein gueltiges Telegramm empfangen?
    boolean hasRecentFrame();
    // Sommerzeit (MESZ) laut letztem gueltigem Telegramm.
    boolean isSummerTime();
    // Zeitpunkt der letzten Minutenmarke in ms der Decoder-Zeitbasis.
    unsigned long getLastMinuteMarkMillis();

    unsigned int getDcf77LastSuccessSyncMinutes();
    void setDcf77SuccessSync();

private:
    byte _signalPin;
    byte _statusLedPin;

    // Zeitbasis
    unsigned long _nowMs;
    unsigned long _lastRaw;
    unsigned long _subUs;
    void updateClock();

    // Entstoerfilter: letzte MYDCF77_FILTER_MS Abtastwerte (1 Bit je ms) und Anzahl HIGH darin
    uint32_t _window;
    byte _ones;
    boolean _state;

    // Pulsauswertung
    unsigned long _riseMs;
    unsigned long _lastPulseRiseMs;
    unsigned long _lastPulseEndMs;
    boolean _lastPulseValid;
    boolean _prevPulseOk;
    unsigned long _lastBadTickMs;
    void onPulse(unsigned long riseMs, unsigned int widthMs);

    // Telegramm
    byte _bits[(MYDCF77_TELEGRAMMLAENGE + 7) / 8];
    byte _bitCount;
    void setBit(byte pos, byte value);
    byte getBit(byte pos);
    boolean decode();
    int bcd(byte start, byte len);
    boolean parityOk(byte start, byte parityBit);

    boolean _frameReady;
    boolean _summerTime;
    unsigned long _minuteMarkMs;
    unsigned long _lastFrameMs;
    boolean _haveFrame;

    // Qualitaet (x16)
    unsigned int _quality16;
    void qualitySample(boolean good);

    unsigned long _lastSyncMs;
    boolean _synced;
};

#endif
