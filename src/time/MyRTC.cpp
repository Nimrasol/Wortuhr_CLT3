/**
 * MyRTC
 * Klasse fuer den Zugriff auf die DS1307/DS3231 Echtzeituhr.
 *
 * @mc       Arduino/RBBB
 * @autor    Christian Aschoff / caschoff _AT_ mac _DOT_ com
 * @version  2.1
 * @created  1.3.2011
 * @updated  16.2.2015
 *
 * Versionshistorie:
 * V 1.1:  - dayOfMonth nach date umbenannt.
 * V 1.2:  - Kompatibilitaet zu Arduino-IDE 1.0 hergestellt.
 * V 1.3:  - getMinutesOfDay eingefuehrt.
 * V 1.4:  - getMinutesOf12HoursDay eingefuehrt.
 * V 1.5:  - Optimierung hinsichtlich Speicherbedarf.
 * V 1.6:  - Verbessertes Debugging.
 * V 1.7:  - Multi-MCU-Faehigkeit hinzugefuegt.
 * V 1.8:  - Auslesen verbessert. Falls die angeforderten 7 Bytes nicht kommen, verwerfen und neu anfordern.
 * V 1.9:  - Macro zum Stellen der Uhr durch die Compile-Zeit von Kee-Labs geklaut und hier eingefuegt.
 * V 2.0:  - DS1307 nach MyRTC umbenannt, weil es jetzt nicht mehr nur um die DS1307 geht.
 *         - Getrennte Logik fuer das Rachtencksignal (SQW) eingefuehrt, danke an Erich M.
 * V 2.1:  - Unterstuetzung fuer die alte Arduino-IDE (bis 1.0.6) entfernt.
 * V 2.2:  - gelegentliche Anzeige unsinniger Zeiten ==> immer zweimal lesen aus der RTC, nur bei identischem
 *           Ergebnis akzeptieren, sonst weiter versuchen, bis zweimal dasselbe Ergebnis kommt 
 */
#include <Wire.h> // Wire library fuer I2C
#include "MyRTC.h"

// #define DEBUG
#include "../core/Debug.h"

/**
 * Initialisierung mit der Adresse der DS1307
 */
MyRTC::MyRTC(int address, byte statusLedPin) : TimeStamp(0, 0, 0, 0, 0, 0) {
    _address = address;
    _statusLedPin = statusLedPin;
    _seconds = 0;
    pinMode(_statusLedPin, OUTPUT);
    digitalWrite(_statusLedPin, LOW);
}

/**
 * Die LED ein- oder ausschalten.
 */
void MyRTC::statusLed(boolean on) {
    if (on) {
        digitalWrite(_statusLedPin, HIGH);
    } else {
        digitalWrite(_statusLedPin, LOW);
    }
}

/**
 * Prueft ein BCD-Byte auf gueltige Ziffern und den Bereich lo..hi.
 */
static boolean bcdInRange(byte val, byte lo, byte hi) {
    if (((val & 0x0F) > 9) || ((val >> 4) > 9)) {
        return false;
    }
    byte dec = (val >> 4) * 10 + (val & 0x0F);
    return (dec >= lo) && (dec <= hi);
}

/**
 * Die Uhrzeit auslesen. Erst wenn zwei Lesungen hintereinander gleich und gueltig sind,
 * werden die Werte uebernommen. Sonst bleiben die zuletzt gueltigen Werte erhalten.
 */
byte MyRTC::readTime() {
    byte raw[7];
    byte prev[7];
    boolean havePrev = false;

    for (byte attempt = 0; attempt < 8; attempt++) {
        Wire.beginTransmission(_address);
        Wire.write((uint8_t) 0x00);
        // false: Repeated Start, der Bus bleibt bis zum requestFrom() belegt.
        if (Wire.endTransmission(false) != 0) {
            continue;
        }
        if (Wire.requestFrom((uint8_t)_address, (uint8_t)7) != 7) {
            while (Wire.available()) {
                Wire.read();
            }
            continue;
        }
        for (byte i = 0; i < 7; i++) {
            raw[i] = Wire.read();
        }
        if (havePrev && (memcmp(raw, prev, 7) == 0)) {
            // Bit 7 Sekunden: Clock Halt (DS1307), Bit 6 Stunden: 12h-Modus, Bit 7 Monat: Jahrhundert (DS3231).
            // Der Wochentag wird nicht geprueft (andere Software speichert Sonntag als 0), er wird nicht gebraucht.
            if ((raw[0] & 0x80) || (raw[2] & 0x40) ||
                !bcdInRange(raw[0], 0, 59) || !bcdInRange(raw[1], 0, 59) || !bcdInRange(raw[2], 0, 23) ||
                !bcdInRange(raw[4], 1, 31) || !bcdInRange(raw[5] & 0x1F, 1, 12) ||
                !bcdInRange(raw[6], 0, 99)) {
                DEBUG_PRINTLN(F("RTC content invalid."));
                return RTC_INVALID;
            }
            _seconds   = bcdToDec(raw[0]);
            _minutes   = bcdToDec(raw[1]);
            _hours     = bcdToDec(raw[2]);
            _dayOfWeek = bcdToDec(raw[3]);
            _date      = bcdToDec(raw[4]);
            _month     = bcdToDec(raw[5] & 0x1F);
            _year      = bcdToDec(raw[6]);
            DEBUG_PRINT(F("Time: "));
            DEBUG_PRINTLN(asString());
            return RTC_OK;
        }
        memcpy(prev, raw, 7);
        havePrev = true;
    }
    DEBUG_PRINTLN(F("RTC read failed."));
    return RTC_BUS_ERROR;
}

/**
 * Die Uhrzeit aus den Variablen in die RTC schreiben (24h-Modus, Clock Halt aus).
 */
boolean MyRTC::writeTime() {
    Wire.beginTransmission(_address);
    Wire.write((uint8_t) 0x00);
    Wire.write(decToBcd(_seconds));
    Wire.write(decToBcd(_minutes));
    Wire.write(decToBcd(_hours));
    Wire.write(decToBcd(_dayOfWeek));
    Wire.write(decToBcd(_date));
    Wire.write(decToBcd(_month));
    Wire.write(decToBcd(_year));
    return Wire.endTransmission() == 0;
}

/**
 * SQW fuer DS1307.
 */
void MyRTC::enableSQWOnDS1307() {
    Wire.beginTransmission(_address);
    Wire.write(0x07); // Datenregister
    Wire.write(0b00010000); // enable 1HZ square wave output
    Wire.endTransmission();
}

/**
 * SQW fuer DS3231.
 */
void MyRTC::enableSQWOnDS3231() {
    Wire.beginTransmission(_address);
    Wire.write(0x0E); // Datenregister
    Wire.write(0b0000000); // enable 1HZ square wave output
    Wire.endTransmission();
}

/**
 * Konvertierung Dezimal zu "Binary Coded Decimal"
 */
byte MyRTC::decToBcd(byte val) {
    return ((val / 10 * 16) + (val % 10));
}

/**
 * Konvertierung "Binary Coded Decimal" zu Dezimal
 */
byte MyRTC::bcdToDec(byte val) {
    return ((val / 16 * 10) + (val % 16));
}

/**
 * Aus einem String zwei Stellen als Zahl bekommen.
 * (Geklaut von Jee-Labs.)
 */
uint8_t MyRTC::conv2d(const char* p) {
    uint8_t v = 0;
    if ('0' <= *p && *p <= '9')
        v = *p - '0';
    return 10 * v + *++p - '0';
}


//
// Setter/Getter
//

void MyRTC::setSeconds(byte seconds) {
    _seconds = seconds;
}

byte MyRTC::getSeconds() {
    return _seconds;
}

