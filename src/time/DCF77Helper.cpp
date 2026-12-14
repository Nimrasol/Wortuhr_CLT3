/**
 * DCF77Helper, Beschreibung siehe DCF77Helper.h.
 */
#include "DCF77Helper.h"

//#define DEBUG
#include "../core/Debug.h"

DCF77Helper::DCF77Helper() {
    _count = 0;
}

/**
 * Ein gueltiges Telegramm hinzufuegen (aelteste Werte vorne).
 */
void DCF77Helper::addSample(MyDCF77* dcf77) {
    for (byte i = 1; i < DCF77HELPER_MAX_SAMPLES; i++) {
        _minutesUtc[i - 1] = _minutesUtc[i];
        _markMs[i - 1] = _markMs[i];
    }
    _minutesUtc[DCF77HELPER_MAX_SAMPLES - 1] = dcf77->getMinutesOfCentury() - (dcf77->isSummerTime() ? 60 : 0);
    _markMs[DCF77HELPER_MAX_SAMPLES - 1] = dcf77->getLastMinuteMarkMillis();
    if (_count < DCF77HELPER_MAX_SAMPLES) {
        _count++;
    }
}

/**
 * Passen alle Telegramme zueinander?
 */
boolean DCF77Helper::samplesOk() {
    if (_count < DCF77HELPER_MAX_SAMPLES) {
        return false;
    }
    for (byte i = 0; i < DCF77HELPER_MAX_SAMPLES - 1; i++) {
        long diffMinutes = (long)(_minutesUtc[i + 1] - _minutesUtc[i]);
        long diffSeconds = (long)((_markMs[i + 1] - _markMs[i] + 500) / 1000);
        if ((diffMinutes < 1) || (diffMinutes > DCF77HELPER_MAX_GAP_MINUTES) ||
            (abs(diffMinutes * 60 - diffSeconds) > DCF77HELPER_TOLERANCE_SECONDS)) {
            DEBUG_PRINT(F("DCF samples mismatch: "));
            DEBUG_PRINT(diffMinutes);
            DEBUG_PRINT(F(" min vs "));
            DEBUG_PRINT(diffSeconds);
            DEBUG_PRINTLN(F(" s"));
            return false;
        }
    }
    return true;
}
