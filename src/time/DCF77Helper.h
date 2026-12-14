/**
 * DCF77Helper
 * Prueft, ob mehrere gueltige DCF77-Telegramme zeitlich zueinander passen.
 *
 * V 2.0 (2026): Vergleich gegen die Laufzeit des Decoders statt gegen die RTC.
 *   - Die letzten DCF77HELPER_MAX_SAMPLES Telegramme muessen chronologisch sein,
 *     hoechstens DCF77HELPER_MAX_GAP_MINUTES auseinander liegen und ihr Minutenabstand
 *     muss auf DCF77HELPER_TOLERANCE_SECONDS genau der gemessenen Laufzeit entsprechen.
 *   - Verglichen wird in UTC (MESZ/MEZ-Kennung), Zeitumstellungen stoeren nicht.
 *   - Eine falsch gehende oder falsch gestellte RTC verhindert die Synchronisation nicht.
 *
 * @autor    Christian Aschoff, A. Mueller (Vorlagen)
 */
#ifndef DCF77HELPER_H
#define DCF77HELPER_H

#include "Arduino.h"
#include "MyDCF77.h"
#include "../../Configuration.h"

class DCF77Helper {
public:
    DCF77Helper();

    void addSample(MyDCF77* dcf77);
    boolean samplesOk();

private:
    byte _count;
    unsigned long _minutesUtc[DCF77HELPER_MAX_SAMPLES];
    unsigned long _markMs[DCF77HELPER_MAX_SAMPLES];
};

#endif
