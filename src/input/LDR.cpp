/**
 * LDR
 * Klasse fuer den Zugriff auf einen lichtabhaengigen Widerstand.
 *
 * @mc       Arduino/RBBB
 * @autor    Christian Aschoff / caschoff _AT_ mac _DOT_ com
 * @version  1.8
 * @created  18.3.2012
 * @updated  16.2.2015
 *
 * Versionshistorie:
 * V 1.1:  - Optimierung hinsichtlich Speicherbedarf.
 * V 1.2:  - Verbessertes Debugging.
 * V 1.3:  - Beschraenkund der LDR-Werte bei autoscale == false.
 * V 1.4:  - Der LDR mapped die Werte jetzt selbst, dadurch wird flackern bei unguenstigen Lichtverhaeltnissen vermindert.
 * V 1.5:  - Der LDR gibt Werte zwischen 0 und 100% zurueck, das ist besser verstaendlich.
 * V 1.6:  - Hysterese eingefuert, damit bei kippeligen Lichtverhaeltnissen kein Flackern auftritt.
 * V 1.7:  - isInverted eingefuehrt.
 * V 1.8:  - Unterstuetzung fuer die alte Arduino-IDE (bis 1.0.6) entfernt.
 */
#include "LDR.h"

// #define DEBUG
#include "../core/Debug.h"

// Autoscale: alle 5 Minuten rueckt jede Grenze 1 Schritt (von 1023) Richtung Messwert. Eine einzelne
// Extremmessung (Taschenlampe) ist so nach spaetestens ~1 Tag vergessen; ueber eine Nacht verschiebt sich
// die Skala um hoechstens ~100 Schritte. Die Spanne bleibt mindestens 4 x LDR_HYSTERESE.
#define LDR_SHRINK_MS 300000UL
#define LDR_MIN_SPAN (4 * LDR_HYSTERESE)

/**
 * Initialisierung mit dem Pin, an dem der LDR haengt.
 * Die Maximalwerte vom LDR koennen automatisch
 * eingemessen werden (LDR_AUTOSCALE).
 * Ansonsten muss man diese Werte im #define-DEBUG-Mode
 * ausmessen und eintragen.
 */
LDR::LDR(byte pin, boolean isInverted) {
  _pin = pin;
  _isInverted = isInverted;
  _lastValue = 1;
  // definierte Starthelligkeit, bis genug Messspanne fuer die Skalierung vorhanden ist
  _outputValue = (LDR_MIN_PERCENT + LDR_MAX_PERCENT) / 2;
#ifdef LDR_AUTOSCALE
  _min = 1023;
  _max = 0;
  _lastShrinkMs = 0;
#else
  _min = LDR_MANUAL_MIN;
  _max = LDR_MANUAL_MAX;
#endif
}

/**
 * Welchen Wert hat der LDR? In Prozent...
 */
byte LDR::value() {
  int rawVal = analogRead(_pin);
  if (_isInverted) {
    rawVal = 1023 - rawVal;
  }

  boolean changed = (rawVal != _lastValue) && ((rawVal == 0) || (rawVal == 1023) || (rawVal > (_lastValue + LDR_HYSTERESE)) || (rawVal < (_lastValue - LDR_HYSTERESE)));
  if (changed) {
    _lastValue = rawVal;
  }

#ifdef LDR_AUTOSCALE
  if (changed) {
    if (rawVal < _min) {
      _min = rawVal;
    }
    if (rawVal > _max) {
      _max = rawVal;
    }
  }
  if ((millis() - _lastShrinkMs >= LDR_SHRINK_MS) && (_max - _min > LDR_MIN_SPAN)) {
    _lastShrinkMs = millis();
    if (_min < _lastValue) {
      _min++;
      changed = true;
    }
    if (_max > _lastValue) {
      _max--;
      changed = true;
    }
  }
  if (!changed || (_max - _min <= LDR_HYSTERESE)) {
    // nichts Neues, oder zu wenig Spanne (map() wuerde bei _min == _max durch null teilen)
    return _outputValue;
  }
  int val = _lastValue;
#else
  if (!changed) {
    return _outputValue;
  }
  int val = constrain(_lastValue, _min, _max);
#endif
  byte mapVal = map(val, _min, _max, 0, 100);
  mapVal = constrain(mapVal, LDR_MIN_PERCENT, LDR_MAX_PERCENT);
  DEBUG_PRINT(F("rawVal: "));
  DEBUG_PRINT(rawVal);
  DEBUG_PRINT(F(" _min: "));
  DEBUG_PRINT(_min);
  DEBUG_PRINT(F(" _max: "));
  DEBUG_PRINT(_max);
  DEBUG_PRINT(F(" mapValue: "));
  DEBUG_PRINTLN(mapVal);
  DEBUG_FLUSH();
  _outputValue = mapVal;
  return _outputValue;
}
