/**
 * Configuration
 * Die Compiler-Einstellungen der Firmware an einer zentralen Stelle.
 *
 * @mc       Arduino/RBBB
 * @autor    Christian Aschoff / caschoff _AT_ mac _DOT_ com
 * @version  1.5
 * @created  23.1.2013
 * @updated  16.2.2015
 *
 * Versionshistorie:
 * V 1.0:  - Erstellt
 * V 1.1:  - ENABLE_LDR und ENABLE_DCF entfernt.
 * V 1.2:  - PWM_DURATION von 50 auf 75 erhoeht.
 * V 1.3:  - MAX_BRIGHTNESS entfernt. Der LDR kann jetzt individuell skalieren.
 *         - PWM_DURATION zurueck auf 50.
 * V 1.4:  - ENABLE_ALARM jetzt im EEPROM.
 *         - PWM_DURATION an neue LDR-Klasse angepasst.
 *         - DCF77_SIGNAL_IS_INVERTED jetzt im EEPROM.
 * V 1.5:  - Diverse Config-Moeglichkeiten fuer die verschiedenen LED-Driver eingefuehrt.
 */
#ifndef CONFIGURATION_H
#define CONFIGURATION_H

/*
 * Selten gebrauchte externe Modi einschalten
 */
// Datumanzeige
//#define USE_STD_MODE_DATE         
// Anzeige der vergangenen Stunden und Minuten seit der letzten erfolgreichen DCF-Synchronisation im Menü EXT_MODE_DCF_SYNC (Standard: ausgeschaltet).
//#define USE_EXT_MODE_DCF_SYNC //war an
// Einstellmöglichkeit Minuten LEDs im/gegen Uhrzeigersinn
//#define USE_EXT_MODE_CORNERS
// Einstellmöglichkeit Zeitverschiebung zum DCF Signal
//#define USE_EXT_MODE_TIME_SHIFT
// LED Test spaltenweise
//#define USE_EXT_MODE_TEST

// Im Menu auswählbare Sprachen aktivieren.
#define ENABLE_LANGUAGE_DE
#define ENABLE_LANGUAGE_CH
#define ENABLE_LANGUAGE_EN
#define ENABLE_LANGUAGE_FR
#define ENABLE_LANGUAGE_IT
#define ENABLE_LANGUAGE_NL
#define ENABLE_LANGUAGE_ES

/*
 * Zusätzliche Schalter, um neue Zusatzfunktionen ein- bzw. auszuschalten.
 */
// Automatischer Rücksprung von STD_MODE_BLANK, wenn DCF-Synchronisation erfolgreich war (Standard: eingeschaltet).
// Nur beim ersten Empfang: nach dem Start oder wenn die letzte Synchronisation mindestens
// AUTO_JUMP_BLANK_GAP_MINUTES zurueckliegt.
#define AUTO_JUMP_BLANK
#define AUTO_JUMP_BLANK_GAP_MINUTES 10

// Automatischer Rücksprung von Abschalt-/Einschaltzeit zu EXT_MODE_NIGHT_OFF/EXT_MODE_NIGHT_ON 
#define FALL_BACK_TIME_NIGHT_MODE 10

// Schaltet für jede Eckled und das Alarmsymbol (Glockensymbol) nur die dazu passende Kathode und
// nicht immer alle ein. Dies verhindert das Glimmen bei richtiger Verdrahtung. Funktioniert noch nicht. (Standard: ausgeschaltet)
//#define USE_INDIVIDUAL_CATHODES

// Beim Einschalten leuchten alle LEDs während 5s
#define LED_TEST_INTRO_ENABLED

/*
 * Alarmfunktion einschalten?
 * Dazu muss ein Lautsprecher an D13 und GND und eine weitere 'Eck-LED' an die 5te Reihe.
 * Dann gibt es einen neuen Modus, direkt nach der normalen Zeitanzeige. Die neue LED
 * blinkt nach dem Moduswechsel und der Alarm ist eingeschaltet. Drueckt man jetzt M+ oder H+ stellt man
 * die Alarmzeit ein, angedeutet durch die blinkende Alarm-LED. Druckt man 10 Sekunden
 * keine Taste, hoert das Blinken auf und die normale Zeit wird wieder angezeigt.
 * Bei erreichen des Alarms piept der Lautpsrecher auf D13. Zum Ausschalten muss der
 * Modus-Taster gedrueckt werden.
 * Weiter unten kommen drei weitere DEFINEs:
 * - SPEAKER ist der Pin, an dem der Lautsprecher haengt.
 * - SPEAKER_FREQUENCY ist die Tonhoehe, wenn der Speaker ein Lautpsrecher ist.
 * - SPEAKER_IS_BUZZER: wenn einkommentiert wird davon ausgegangen, dass am Pin SPEAKER ein Buzzer haengt (Reichelt: SUMMER TDB 05).
 */
//#define ALARM
#define SPEAKER_FREQUENCY 200000
#define MAX_BUZZ_TIME_IN_MINUTES 10
#define SPEAKER_IS_BUZZER

/*
 * Die Status-LEDs koennen hier durch auskommentieren ausgeschaltet werden.
 * Default: eingeschaltet
 */
#define ENABLE_DCF_LED
#define ENABLE_SQW_LED

/*
 * Hardware: CLT-Platine mit NeoPixel-Streifen (Pinbelegung im Sketch).
 * Die Treiber fuer andere Platinen und LED-Typen wurden entfernt.
 */
//#define RGB_LEDS
#define RGBW_LEDS
//#define MATRIX_XXL

/*
 * Clock model: 350 = CLT 3-50, 345 = CLT 3-45.
 * Both use the same board and pins; only the order of the LEDs in the strip differs.
 */
#ifndef CLOCK_MODEL
#define CLOCK_MODEL 350
#endif
#if (CLOCK_MODEL != 350) && (CLOCK_MODEL != 345)
#error "CLOCK_MODEL must be 350 (CLT 3-50) or 345 (CLT 3-45)"
#endif

/*
 * Welche Uhr soll benutzt werden?
 */
#define DS1307
// #define DS3231

/*
 * Welche IR-Fernbedienung soll benutzt werden?
 */
// Ohne IR-Empfaenger REMOTE_NO_REMOTE einkommentieren; sonst wird die CLT-Fernbedienung verwendet.
//#define REMOTE_NO_REMOTE

// kann separat oder zusätzlich zu einer IR-Fernbedienung genutzt werden
#define REMOTE_BLUETOOTH

// Möglichkeit um Events (Geburts-, Jahres-, Feiertage) mit Laufschrift und Effekt zu konfigurieren
//#define EVENTS

/*
 *
 * Seltener zu aendernde Einstellungen...
 *
 */

// ------------------ Tasten ---------------------
/*
 * Die Zeit in Millisekunden, innerhalb derer Prellungen der Taster nicht als Druecken zaehlen.
 * (Und damit auch die Tastaturwiederholrate)
 * Default: 300
 */
#define BUTTON_TRESHOLD 300

// ------------------ DCF77-Empfaenger ---------------------
/*
 * Bei einer Verwendung eines analogen Pins die naechsten zwei Zeilen einkommentieren.
 * Default: ausgeschaltet
 */
// #define MYDCF77_SIGNAL_IS_ANALOG
// #define MYDCF77_ANALOG_SIGNAL_TRESHOLD 600
/*
 * Die Telegrammlaenge (Bits 0..58).
 */
#define MYDCF77_TELEGRAMMLAENGE 59
/*
 * Entstoerfilter: Fensterlaenge in ms (Mehrheitsentscheid, 1 Abtastwert je ms, mit Hysterese).
 * Einzelne Stoerspitzen und Aussetzer bis ca. der halben Fensterlaenge werden unterdrueckt,
 * ebenso dichte Stoerungen (z.B. PWM gedimmter LEDs) mit deutlich unter 50% Tastgrad.
 * Default: 32 (erlaubt: 8 - 32)
 */
#define MYDCF77_FILTER_MS 32
/*
 * Pulsbreiten in ms. Kuerzer als MIN gilt als Stoerung, bis BIT_THRESHOLD als 0,
 * bis MAX als 1, laenger als Fehler. Nominal: 100 ms = 0, 200 ms = 1.
 * Bei Bedarf mit #define DEBUG in MyDCF77.cpp ausmessen.
 */
#define MYDCF77_PULSE_MIN 40
#define MYDCF77_PULSE_BIT_THRESHOLD 150
#define MYDCF77_PULSE_MAX 280
/*
 * Erlaubte Abweichung der Pulsabstaende (1000 ms bzw. 2000 ms an der Minutenmarke) in ms.
 */
#define MYDCF77_INTERVAL_TOLERANCE 120
/*
 * Freilaufender Timer1 (Prescaler 1024) als Zeitbasis fuer den Decoder. Er laeuft auch
 * weiter, wenn die LED-Ausgabe (NeoPixel show()) die Interrupts sperrt. millis() verliert
 * dabei Zeit. Timer1 darf dann nicht anderweitig benutzt werden (analogWrite an D9/D10).
 * Auskommentieren, um millis() zu benutzen.
 */
#define MYDCF77_USE_TIMER1
/*
 * Fuer wieviele DCF77-Telegramme muessen die Zeitabstaende stimmen?
 * Die Abstaende werden gegen die Laufzeit des Decoders geprueft (nicht gegen die RTC).
 * Default: 3
 */
#define DCF77HELPER_MAX_SAMPLES 3
// Maximaler Abstand zwischen zwei gueltigen Telegrammen in Minuten und Toleranz in Sekunden.
#define DCF77HELPER_MAX_GAP_MINUTES 20
#define DCF77HELPER_TOLERANCE_SECONDS 10
/*
 * Ist das Signal invertiert (z.B. ELV-Empfaenger)?
 * Steht im EEPROM und wird im Menue "DC" mit M+ / H+ umgeschaltet.
 */

// ------------------ Lichtabhaengiger Widerstand ---------------------
/*
 * Sollen die Grenzwerte vom LDR automatisch angepasst werden? Bei einem Neustart der QlockTwo kann
 * das Display flackern, dann muss man einmal ueber den LDR 'wischen', damit er verschiedene
 * Messwerte bekommt. Ohne AUTOSCALE werden die manuellen Min-/Max-Werte genommen.
 * Default: eingeschaltet.
 */
#define LDR_AUTOSCALE
#define LDR_MANUAL_MIN 0
#define LDR_MANUAL_MAX 1023
/*
 * Die Menge der Werte fuer die Glaettung. Mehr Werte bringen bessere Ergebnisse aber
 * brauchen auch mehr Zeit (und mehr Speicher! / Gleitender Mittelwert)
 * Ab der Version 3.4.2 obsolet.
 * Default: 32
 * #define LDR_MEAN_COUNT 32
 */
/*
 * Der Hysterese-Trashold.
 * Default: 50
 */
#define LDR_HYSTERESE 50
/*
 * Die LDR-Werte werden auf Prozent gemappt.
 * Hier koennen diese Werte beschnitten werden,
 * falls man eine minimale oder maximale
 * Helligkeit vorgeben moechte.
 */
#define LDR_MIN_PERCENT 5
#define LDR_MAX_PERCENT 100
/*
 * LDR-Check-Raten. Dieser Wert beeinflusst, wie schnell
 * sich die Displayhelligkeit an neue LDR-Werte anpasst
 * und ist vom LedDriver abhaengig.
 * Der Wert ist der Trashold in Millisekunden, bevor eine
 * neue Anpassung stattfindet.
 */
#define LDR_CHECK_RATE 10

#endif
