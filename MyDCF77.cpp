/**
 * MyDCF77
 * Klasse fuer die Auswertung des DCF77-Zeitsignals. Beschreibung siehe MyDCF77.h.
 *
 * Ablauf:
 *   poll() -> gleitendes Fenster (Entstoerung) -> Flanken -> onPulse(Beginn, Breite)
 *   onPulse: Abstand zum vorigen Puls 1 s = naechstes Bit, 2 s = Minutenmarke.
 *   An der Minutenmarke wird das vorige Telegramm dekodiert, wenn es exakt 59 Bits hat.
 */
#include "MyDCF77.h"

//#define DEBUG
#include "Debug.h"

#if defined(MYDCF77_USE_TIMER1) && defined(TCNT1)
#define DCF_TIMER1
// Timer1 mit Prescaler 1024: Mikrosekunden pro Tick (64 bei 16 MHz).
#define DCF_US_PER_TICK (1024000000UL / F_CPU)
#endif

#if (MYDCF77_FILTER_MS > 32) || (MYDCF77_FILTER_MS < 8)
#error MYDCF77_FILTER_MS muss zwischen 8 und 32 liegen.
#endif
// Mehrheitsentscheid im Fenster mit Hysterese; die Flanke liegt FILTER_DELAY ms vor dem Umschalten.
#define FILTER_HYST (MYDCF77_FILTER_MS / 16)
#define FILTER_ON (MYDCF77_FILTER_MS / 2 + FILTER_HYST)
#define FILTER_OFF (MYDCF77_FILTER_MS / 2 - FILTER_HYST)
#define FILTER_DELAY (FILTER_ON + 1)

#define NO_FRAME 0xFF
// Luecke, bis zu der zwei Pulsteile als ein Puls mit Aussetzer gelten
#define MERGE_GAP_MS 50
#define RECENT_FRAME_MS 180000UL
// Ohne Puls nach dieser Zeit gilt jede weitere Sekunde als schlecht.
#define SIGNAL_LOST_MS 2500UL

MyDCF77::MyDCF77(byte signalPin, byte statusLedPin) : TimeStamp(0, 0, 0, 0, 0, 0) {
    _signalPin = signalPin;
#ifndef MYDCF77_SIGNAL_IS_ANALOG
    pinMode(_signalPin, INPUT);
#endif
    _statusLedPin = statusLedPin;
    pinMode(_statusLedPin, OUTPUT);
    digitalWrite(_statusLedPin, LOW);

    _nowMs = 0;
    _lastRaw = 0;
    _subUs = 0;
    _synced = false;
    _lastSyncMs = 0;
    _summerTime = false;
    reset();
}

void MyDCF77::begin() {
#ifdef DCF_TIMER1
    // Freilaufend (Normal Mode), Prescaler 1024. Ueberschreibt die PWM-Einstellung des Cores fuer D9/D10.
    TCCR1A = 0;
    TCCR1B = _BV(CS12) | _BV(CS10);
    _lastRaw = TCNT1;
#else
    _lastRaw = micros();
#endif
    _subUs = 0;
    reset();
}

void MyDCF77::reset() {
    _window = 0;
    _ones = 0;
    _state = false;
    _riseMs = 0;
    _lastPulseRiseMs = 0;
    _lastPulseEndMs = 0;
    _lastPulseValid = false;
    _prevPulseOk = false;
    _lastBadTickMs = _nowMs;
    _bitCount = NO_FRAME;
    _frameReady = false;
    _haveFrame = false;
    _lastFrameMs = 0;
    _minuteMarkMs = 0;
    _quality16 = 0;
}

void MyDCF77::statusLed(boolean on) {
    digitalWrite(_statusLedPin, on ? HIGH : LOW);
}

boolean MyDCF77::signal(boolean signalIsInverted) {
#ifdef MYDCF77_SIGNAL_IS_ANALOG
    boolean val = analogRead(_signalPin) > MYDCF77_ANALOG_SIGNAL_TRESHOLD;
#else
    boolean val = (digitalRead(_signalPin) == HIGH);
#endif
    return signalIsInverted ? !val : val;
}

boolean MyDCF77::filteredSignal() {
    return _state;
}

/**
 * Zeitbasis (_nowMs) fortschreiben.
 */
void MyDCF77::updateClock() {
#ifdef DCF_TIMER1
    uint16_t t = TCNT1;
    _subUs += (unsigned long)(uint16_t)(t - (uint16_t)_lastRaw) * DCF_US_PER_TICK;
#else
    unsigned long t = micros();
    _subUs += t - _lastRaw;
#endif
    _lastRaw = t;
    while (_subUs >= 1000) {
        _subUs -= 1000;
        _nowMs++;
    }
}

boolean MyDCF77::poll(boolean signalIsInverted) {
    unsigned long before = _nowMs;
    updateClock();
    // Gleitendes Fenster: je Millisekunde ein Abtastwert. Grosse Luecken (blockierte loop)
    // werden mit dem aktuellen Pegel aufgefuellt, hoechstens ein volles Fenster.
    unsigned long dt = _nowMs - before;
    if (dt > MYDCF77_FILTER_MS) {
        dt = MYDCF77_FILTER_MS;
    }
    if (dt) {
        boolean raw = signal(signalIsInverted);
        while (dt--) {
            if (_window & (1UL << (MYDCF77_FILTER_MS - 1))) {
                _ones--;
            }
            _window <<= 1;
            if (raw) {
                _window |= 1;
                _ones++;
            }
        }
    }

    if (!_state && (_ones >= FILTER_ON + 1)) {
        _state = true;
        _riseMs = _nowMs - FILTER_DELAY;
    } else if (_state && (_ones <= FILTER_OFF - 1)) {
        _state = false;
        onPulse(_riseMs, (unsigned int)min(_nowMs - FILTER_DELAY - _riseMs, 60000UL));
    }

    // Signalverlust: jede weitere Sekunde ohne Puls ist eine schlechte Sekunde.
    if (_lastPulseValid && (_nowMs - _lastPulseRiseMs > SIGNAL_LOST_MS) && (_nowMs - _lastBadTickMs >= 1000)) {
        _lastBadTickMs = _nowMs;
        _bitCount = NO_FRAME;
        _prevPulseOk = false;
        qualitySample(false);
    }

    if (_frameReady) {
        _frameReady = false;
        return true;
    }
    return false;
}

/**
 * Ein entstoerter Puls ist zu Ende.
 */
void MyDCF77::onPulse(unsigned long riseMs, unsigned int widthMs) {
    if (widthMs < MYDCF77_PULSE_MIN) {
        // Stoerung, die den Filter ueberlebt hat: ignorieren, aber in der Qualitaet anzeigen.
        qualitySample(false);
        DEBUG_PRINT(F("DCF glitch "));
        DEBUG_PRINTLN(widthMs);
        return;
    }

    unsigned long interval = riseMs - _lastPulseRiseMs;
    boolean haveLast = _lastPulseValid;
    if (haveLast && (interval < 1000 - MYDCF77_INTERVAL_TOLERANCE)) {
        // Zu frueh fuer den naechsten Sekundenpuls. Beginnt er kurz nach dem Ende des vorigen,
        // war es ein Aussetzer im Puls: Bit aus der Gesamtlaenge neu bestimmen. Sonst Stoerung ignorieren.
        unsigned long total = riseMs + widthMs - _lastPulseRiseMs;
        if ((riseMs - _lastPulseEndMs < MERGE_GAP_MS) && (total <= MYDCF77_PULSE_MAX) &&
            (_bitCount != NO_FRAME) && (_bitCount > 0)) {
            setBit(_bitCount - 1, (total >= MYDCF77_PULSE_BIT_THRESHOLD) ? 1 : 0);
            _lastPulseEndMs = riseMs + widthMs;
        } else {
            qualitySample(false);
        }
        DEBUG_PRINT(F("DCF early pulse "));
        DEBUG_PRINTLN(interval);
        return;
    }
    _lastPulseRiseMs = riseMs;
    _lastPulseEndMs = riseMs + widthMs;
    _lastPulseValid = true;
    _lastBadTickMs = riseMs + SIGNAL_LOST_MS - 1000;

    boolean pulseOk = (widthMs <= MYDCF77_PULSE_MAX);
    byte bit = (widthMs >= MYDCF77_PULSE_BIT_THRESHOLD) ? 1 : 0;

    DEBUG_PRINT(F("DCF pulse "));
    DEBUG_PRINT(widthMs);
    DEBUG_PRINT(F(" ms, interval "));
    DEBUG_PRINTLN(interval);

    if (haveLast && (interval >= 2000 - MYDCF77_INTERVAL_TOLERANCE) && (interval <= 2000 + MYDCF77_INTERVAL_TOLERANCE)) {
        // Minutenmarke: die Luecke selbst ist eine korrekte Sekunde.
        qualitySample(_prevPulseOk);
        qualitySample(_prevPulseOk);
        if (_bitCount == MYDCF77_TELEGRAMMLAENGE) {
            if (decode()) {
                _minuteMarkMs = riseMs;
                _lastFrameMs = riseMs;
                _haveFrame = true;
                _frameReady = true;
            } else {
                // vollstaendiges, aber falsches Telegramm (Bitfehler): deutlich abwerten
                for (byte i = 0; i < 4; i++) {
                    qualitySample(false);
                }
            }
        }
        _bitCount = 0;
    } else if (haveLast && (interval >= 1000 - MYDCF77_INTERVAL_TOLERANCE) && (interval <= 1000 + MYDCF77_INTERVAL_TOLERANCE)) {
        qualitySample(_prevPulseOk);
    } else {
        // Falscher Abstand (Stoerpuls, fehlender Puls, Start): Telegramm verwerfen.
        if (haveLast) {
            qualitySample(false);
        }
        _bitCount = NO_FRAME;
    }

    _prevPulseOk = pulseOk;
    if (!pulseOk) {
        _bitCount = NO_FRAME;
    } else if (_bitCount < MYDCF77_TELEGRAMMLAENGE) {
        setBit(_bitCount++, bit);
    } else {
        // mehr als 59 Bits ohne Minutenmarke (z.B. Schaltsekunde): verwerfen
        _bitCount = NO_FRAME;
    }
}

void MyDCF77::qualitySample(boolean good) {
    int q = _quality16;
    q += ((good ? 1600 : 0) - q) / 16;
    _quality16 = q;
}

byte MyDCF77::getQuality() {
    return (_quality16 + 8) / 16;
}

boolean MyDCF77::hasRecentFrame() {
    return _haveFrame && (_nowMs - _lastFrameMs < RECENT_FRAME_MS);
}

boolean MyDCF77::isSummerTime() {
    return _summerTime;
}

unsigned long MyDCF77::getLastMinuteMarkMillis() {
    return _minuteMarkMs;
}

void MyDCF77::setBit(byte pos, byte value) {
    if (value) {
        _bits[pos >> 3] |= (1 << (pos & 7));
    } else {
        _bits[pos >> 3] &= ~(1 << (pos & 7));
    }
}

byte MyDCF77::getBit(byte pos) {
    return (_bits[pos >> 3] >> (pos & 7)) & 1;
}

/**
 * BCD-Feld ab start mit len Bits lesen (Einer: 4 Bits, Rest Zehner). -1 bei ungueltiger Ziffer.
 */
int MyDCF77::bcd(byte start, byte len) {
    static const byte weights[] = {1, 2, 4, 8, 10, 20, 40, 80};
    byte units = 0;
    byte tens = 0;
    for (byte i = 0; i < len; i++) {
        if (getBit(start + i)) {
            if (i < 4) units += weights[i];
            else tens += weights[i];
        }
    }
    if ((units > 9) || (tens > 90)) {
        return -1;
    }
    return tens + units;
}

/**
 * Gerade Paritaet ueber die Bits start..parityBit (einschliesslich).
 */
boolean MyDCF77::parityOk(byte start, byte parityBit) {
    byte ones = 0;
    for (byte i = start; i <= parityBit; i++) {
        ones += getBit(i);
    }
    return (ones % 2) == 0;
}

/**
 * Telegramm pruefen und erst bei Erfolg uebernehmen.
 */
boolean MyDCF77::decode() {
    // Startbit M = 0, Startbit S = 1, genau eine der Zonen MESZ/MEZ
    if (getBit(0) != 0 || getBit(20) != 1 || getBit(17) == getBit(18)) {
        DEBUG_PRINTLN(F("DCF frame: M/S/Z failed"));
        return false;
    }
    if (!parityOk(21, 28) || !parityOk(29, 35) || !parityOk(36, 58)) {
        DEBUG_PRINTLN(F("DCF frame: parity failed"));
        return false;
    }
    int minutes = bcd(21, 7);
    int hours = bcd(29, 6);
    int date = bcd(36, 6);
    int dayOfWeek = bcd(42, 3);
    int month = bcd(45, 5);
    int year = bcd(50, 8);
    if (minutes < 0 || minutes > 59 || hours < 0 || hours > 23 || month < 1 || month > 12 ||
        year < 0 || dayOfWeek < 1 || dayOfWeek > 7 || date < 1) {
        DEBUG_PRINTLN(F("DCF frame: range failed"));
        return false;
    }
    static const byte daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    byte maxDate = daysInMonth[month - 1] + (((month == 2) && (year % 4 == 0)) ? 1 : 0);
    if (date > maxDate) {
        DEBUG_PRINTLN(F("DCF frame: date failed"));
        return false;
    }
    // Wochentag aus dem Datum (Sakamoto, 0 = Sonntag) muss passen; DCF: 1 = Montag ... 7 = Sonntag.
    static const byte t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = 2000 + year - (month < 3 ? 1 : 0);
    byte w = (y + y / 4 - y / 100 + y / 400 + t[month - 1] + date) % 7;
    if (w != (dayOfWeek % 7)) {
        DEBUG_PRINTLN(F("DCF frame: weekday failed"));
        return false;
    }

    set(minutes, hours, date, dayOfWeek, month, year);
    _summerTime = getBit(17);
    DEBUG_PRINT(F("DCF frame ok: "));
    DEBUG_PRINTLN(asString());
    return true;
}

/*
 * Vergangene Minuten seit der letzten erfolgreichen Synchronisation, gesaettigt bei 99:59.
 */
unsigned int MyDCF77::getDcf77LastSuccessSyncMinutes() {
    if (!_synced) {
        return 5999;
    }
    return (unsigned int)min((_nowMs - _lastSyncMs) / 60000UL, 5999UL);
}

void MyDCF77::setDcf77SuccessSync() {
    _lastSyncMs = _nowMs;
    _synced = true;
}
