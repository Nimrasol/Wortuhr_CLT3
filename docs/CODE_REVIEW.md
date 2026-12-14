# Wortuhr CLT 3-50 V1.1 · Firmware-Review

## Umsetzung (14.12.2026)

Die Befunde unten beschreiben den Stand **vor** der Überarbeitung. Umgesetzt:

| Bereich | Änderung | Dateien |
|---|---|---|
| DCF-Decoder | Neu, flankenbasiert: Pulsbreite (<150 ms = 0, bis 280 ms = 1) und Pulsabstand (1 s, 2 s an der Minutenmarke ±120 ms). Ein Telegramm gilt nur mit exakt 59 Bits. Fehlender Puls, falscher Abstand oder Überlänge verwerfen das Telegramm. | MyDCF77.* |
| Entstörung | Gleitendes 32-ms-Fenster mit Mehrheitsentscheid und Hysterese. Zu frühe Pulse (<880 ms nach dem letzten) werden ignoriert. Ein Aussetzer mitten im Puls wird überbrückt (Teile <50 ms auseinander werden zusammengelegt). | MyDCF77.cpp |
| Zeitbasis | Freilaufender Timer1 (Prescaler 1024), läuft auch während `show()` weiter. Abschaltbar mit `MYDCF77_USE_TIMER1`. Decoder startet erst am Ende von `setup()`. | MyDCF77.cpp, Configuration.h |
| Plausibilität | Parität, BCD-Ziffern, Bereiche, Monatslänge, Schaltjahr, Wochentag passend zum Datum. Werte werden erst nach bestandener Prüfung übernommen. | MyDCF77.cpp |
| Zeitfolge | Helper vergleicht die Telegramme mit der Laufzeit des Decoders statt mit der RTC: chronologisch, ≤20 min Abstand, ±10 s, in UTC. Keine Heap-Objekte mehr. | DCF77Helper.* |
| Menü | Neuer Punkt nach „FB“: oben `OK` / `DC` / `DI`, unten Qualität 0–99 %, Ecken = entstörter Puls. M+/H+ schaltet die Polarität um. | Modes.h, Sketch |
| RTC | Jede Transaktion geprüft, Versuche gezählt, gültig erst nach zwei gleichen und plausiblen Lesungen (CH-Bit, 12h-Modus, BCD, Bereiche). Bei Fehlern bleiben die letzten Werte stehen. Beim Start wird nur bei leerer oder angehaltener RTC geschrieben, nie bei Busfehler. `resetSeconds()` prüft durch Zurücklesen. | MyRTC.*, Sketch |
| TimeStamp | Schaltjahr `% 4`, `365UL`, ein gemeinsamer Textpuffer statt 17 Byte pro Objekt. | TimeStamp.* |
| SQW | Der Interrupt zählt nur noch; Auswertung atomar in `loop()`. Ersatztakt aus `millis()`, falls SQW ausfällt. | Sketch |
| Nachtmodus | Halboffenes Fenster [Aus, Ein), ausgewertet beim Wechsel, also auch nach einem Neustart. Deaktiviert, wenn beide Zeiten gleich sind. | Sketch |
| Audit-Fixes | RTC prüft den Wochentag nicht mehr (Sonntag = 0 aus anderer Software löschte sonst die Zeit). Manuelles BLANK wird nachts nicht zu NIGHT und wacht daher am Ende der Nacht nicht auf. Der Rücksprungzähler wird beim Eintritt in die Nacht gestoppt. Entfernt: EXT_MODE_DCF_DEBUG (ersetzt durch das neue Menü), AnalogButton (unbenutzt), review/model.js (alter Decoder). | MyRTC.cpp, Sketch, Modes.h, MyDCF77.* |
| Audit 2 | AUTO_JUMP_BLANK weckt im Nachtfenster nie, auch nicht aus BLANK. Nachtfenster-Logik als `TimeStamp::inRange()` mit Tests. RTC-Registerprüfung mit Wire-Attrappe getestet. | Sketch, TimeStamp.*, review/ |
| Audit 3 | Dunkelschalten per Fernbedienung bleibt auch im Nachtfenster BLANK. Treiber und Pinbelegungen anderer Platinen, LED-Typen und Fernbedienungen entfernt (-1900 Zeilen; DotStar, LPD8806, LedControl nicht mehr nötig). Firmware-Build mit avr-g++ in `review/avr/build.sh`, Teil von `run_tests.sh`: 29 400 Byte Flash, 1148 Byte RAM statisch (mit NeoPixel-Platzhalter). | Sketch, Configuration.h, LedDriver.h, Effects.h, README.md, review/ |
| AUTO_JUMP_BLANK | Weckt das Display nur noch beim ersten Empfang (nach dem Start oder nach ≥10 min ohne Sync), nicht mehr jede Minute. | Sketch, Configuration.h |
| CLT 3-45 | Eine Firmware für beide Modelle: `CLOCK_MODEL` 350/345 wählt die LED-Reihenfolge (aus der 3-45-Originalfirmware übernommen). Nur noch die 10 Buchstabenzeilen werden ausgegeben. Der Build wird für beide Modelle geprüft. | Configuration.h, LedDriverNeoPixel.cpp, Sketch, review/ |
| Audit 4 | Sketch heißt jetzt `Wortuhr_CLT3.ino` (Ordnername nach `git clone`). Alte HEX-Datei entfernt. LED-Zuordnung in `LedMap.h` mit Test für beide Modelle. CI führt die Host-Tests aus, Core 1.8.8 und NeoPixel 1.16.0 fest, kein zweites Release beim erneuten Ausführen eines Laufs. | Sketch, LedMap.h, LedDriverNeoPixel.cpp, build.yml, review/ |
| Review 5 | IR-Fernbedienung: kein LED-Bild senden, solange ein IR-Signal einlaeuft (max. 150 ms), weil `show()` die Interrupts 4,6 ms sperrt. Lichtsensor: Autoscale-Grenzen ruecken alle 5 min einen Schritt zurueck, eine Extremmessung verbiegt die Skala nicht mehr dauerhaft; Host-Test dazu. | Sketch, MyIRremote.*, LDR.*, review/ |
| Audit 6 | Wirkungslose bzw. schaedliche Schalter entfernt (`RGB_LEDS`/`RGBW_LEDS`, `USE_INDIVIDUAL_CATHODES`, `MATRIX_XXL`, `MYDCF77_SIGNAL_IS_ANALOG`, `setLinesToWrite`). Basisklasse `LedDriver` in `LedDriverNeoPixel` aufgeloest. IR-Bibliothek auf NEC-Empfang gekuerzt (-750 Zeilen). Fernbedienung "Zeit H+" wirkt auch im ersten Menuepunkt. Test fuer das Laden/Speichern der Einstellungen. Doku-Pushes erzeugen kein Release mehr. Hinweis zur Sprachwahl nach Aenderung von `ENABLE_LANGUAGE_*`. | Configuration.h, Sketch, LedDriverNeoPixel.*, MyIRremote.*, Renderer.cpp, MyDCF77.cpp, Effects.cpp, Modes.h, build.yml, review/, Doku |
| Struktur | Quellen nach `src/` (core, time, display, display/words, input, extras), Tests nach `test/` (stubs, avr), Changelog nach `docs/`. Sketch, `Configuration.h` und `Version.h` bleiben oben. Includes relativ. | alle |
| Sonstiges | Keine leeren LED-Frames mehr im BLANK/NIGHT-Modus. Wire-Timeout (falls der Core ihn kennt). PON = −1 per `#if` ausgeschlossen. LDR: Starthelligkeit, keine Division durch null. EEPROM: alle Werte geprüft, Kennung wird zuletzt geschrieben, kein Dauerschreiben bei negativer Zeitverschiebung. Helligkeitsbalken begrenzt. Ziffern 5 statt 7 Zeilen. Bluetooth-Parser blockiert nicht und verarbeitet jede Zahl. DCF-Sync-Alter gesättigt. | diverse |

Nicht umgesetzt: GRBW-Weißkanal (Gestaltungsfrage), festgehaltene Bibliotheksstände und inaktive Varianten (EVENTS, Effects, ALARM, andere Treiber).

Tests (Details unter „Tests“): `python review/dcf_sim.py` ist eine zeilengetreue Python-Nachbildung des Decoders mit Störszenarien: LED-PWM 28/40 %, zufällige Störungen, Pollpausen, kurze und lange Pulse, ungültige Telegramme, Helper. Alle bestehen. Bei 45 % PWM-Tastgrad ist die Grenze erreicht. Bei etwa 5 zufälligen Störungen pro Sekunde (3–16 ms) gehen rund 40 % der Minuten verloren; die Anzeige fällt dann auf etwa 80 %. `review/replay.cpp` testet den C++-Code selbst. Unter WSL mit g++ 15 bestehen alle 18 Prüfungen (`sh review/run_tests.sh`). MyRTC, Settings und LDR wurden nur mit Stubs übersetzt, der Sketch (.ino) gar nicht. Kein AVR-Build, nicht auf der Uhr getestet.


Geprüft wurde der lokale Quellstand mit BOARD_CLT, NeoPixel GRBW, DS1307, LDR-Autoskalierung, CLT-Infrarot und Bluetooth (Configuration.h:42–132,266). Zeilen mit „Sketch“ beziehen sich auf CLT3-50_V_1_1.ino. DCF liegt auf D9, SQW auf D2, IR auf D10 und der Streifen auf D13 (Sketch:352–374). Der konkrete Controller, die installierten Bibliotheksversionen, die Empfängerpolarität und die Übereinstimmung der HEX-Datei mit dem Quelltext sind unbekannt.

**Empfehlung:** Zuerst verhindern, dass unvollständige Daten die Uhr stellen oder Fehler beim RTC-Zugriff als Erfolg gelten. Dann die Signalaufnahme von der Anzeige entkoppeln. Eine Änderung von MYDCF77_MEANSTARTVALUE bleibt wirkungslos. Das Makro wird definiert, aber im Decoder nie gelesen.

## DCF77 und Zeitübernahme

### 1 · Hoch · Eine fehlende Marke kann als Minutenwechsel gelten

MyDCF77.cpp:161–186,307–319,419–465. Jede Sekunde erzeugt ein Bit, auch die leere Sekunde. Die Schreibposition springt nach 60 Einträgen auf null. Bei jeder leeren Sekunde läuft decode() ohne Längenprüfung. clearBits() hinterlässt Nullen. Fehlt der Impuls für Bit 58 und wäre die Datumsparität null, passen alle Prüfungen bereits nach 58 empfangenen Bits. Umgekehrt verhindert ein einziger aktiver Messwert in der Pause den Aufruf. Die normale Minutenlücke ist keine Schaltsekunde.

**Konsequenz:** Die Meldung kann eine Sekunde zu früh kommen. Der Helper vergleicht nur ganze Minuten. Die falsche Phase kann daher bis zum Stellen der RTC durchkommen. Das Modell unten zeigt den Decoderzeitpunkt, keinen beobachteten RTC-Schreibzugriff.

**Änderung:** Erst nach einer erkannten Grenze sammeln. Pro gültigem Puls ein Bit zählen. Bei der nächsten bestätigten Grenze exakt 59 Datenbits verlangen, die Pause nie speichern. Bei Überlänge, ungültiger Pulsbreite oder Abtastlücke den Rahmen verwerfen und neu synchronisieren. Eine angekündigte Schaltsekunde separat behandeln oder die betroffene Minute bewusst auslassen. Den Beginn des ersten Pulses der neuen Minute zeitlich erfassen und als Bit 0 des nächsten Rahmens behalten.

### 2 · Hoch · Die Arbeitslast entscheidet über den Bitwert

MyDCF77.cpp:99–119,146–164. Gemessen wird der Anteil aktiver Schleifendurchläufe. Die elf Zeitfenster dienen der Phasenschätzung. Sie gleichen ungleichmäßige Abtastung bei der Bitentscheidung nicht aus. Bei gleichmäßigem 1-ms-Takt liefert ein 200-ms-Puls 200/1000. Fehlen 50 ms innerhalb des Pulses, bleiben 150/950 = 15,8 %. Das unterschreitet die Schwelle von 17 %. Ein kurzer Störer wird als Nullbit gewertet. Es gibt keinen Zustand „unbekannt“.

Konkrete Lücken entstehen bei Serial.parseInt() mit 50 ms Timeout je Wartephase (Sketch:629,1322–1330), dem Tastendruck bis fünf Sekunden (1433–1440) und dem Starttest mit vier Schleifen à nominell zwei Sekunden (789–813). poll() holt pro Aufruf nur ein Zeitfenster nach und ordnet den aktuellen Pegel dabei vergangenen Fenstern zu. Der Zeitanker wird schon im globalen Konstruktor gesetzt (MyDCF77.cpp:60–61).

**Änderung:** Empfang nach der Initialisierung explizit starten. Beide Flanken mit unabhängig laufendem Zähler erfassen, im Hauptprogramm kurze Störungen filtern und Pulsbreite sowie Abstand der Pulsanfänge prüfen. Alternativ zeitlich gleichmäßig abtasten und Lücken erkennen. Grenzen anhand gemessener Pulsverteilungen des Moduls festlegen. Bei verrauschtem Signal kann die zeitgewichtete Integration in festen Fenstern sinnvoll bleiben. Keine alten Messungen erfinden.

### 3 · Hoch · Anzeige und Zeitbasis beeinflussen einander

LedDriverNeoPixel.cpp:28–41,92–100,273 und Sketch:1271–1274,1389–1407. Bei 115 RGBW-Pixeln und 800 kHz dauert die Datenübertragung rechnerisch 4,6 ms. Auf klassischem AVR sperrt die übliche Adafruit-Implementierung dabei Interrupts. Das kann millis()/micros() Zeit kosten und die IR-Abtastung unterbrechen. Die genaue Abweichung hängt von Plattform und Bibliothek ab. Besonders relevant sind Fades, Helligkeitsänderungen und der Starttest. Selbst bei BLANK/NIGHT wird im Aktualisierungspfad ein leerer Frame gesendet. Nur der Refresh-Pfad ist gesperrt.

MyDCF77.cpp:151–158,182–202. Bei Stille bleibt pos auf null und trägt +5 zur Driftkorrektur bei. Gleich hohe Maxima bevorzugen das erste Fenster. Die Wartezeit nach Auswertung beträgt 5 × 90.909 µs ≈ 455 ms. Sie ist kein gemessener Minutenbeginn. Auch ein durchgehend korrektes Bitmuster garantiert keine genaue Sekundenphase.

**Änderung:** Leere oder unsichere Fenster aus der Phasenschätzung nehmen, bei Signalverlust den Gleichlauf neu suchen. Nur tatsächlich geänderte Frames senden, Übergänge nach verstrichener Zeit steuern. Bei ATmega328P wäre D9 per Pin-Change-Interrupt mit freilaufendem Timer1 ein Kandidat. Vorher Controller und Timerbelegung prüfen (MyIRremoteInt.h:68–74). Während show() bleibt auch dieser Interrupt verzögert. SQW als unabhängige Referenz zur Messung nutzen. Den RTC-Schreibzeitpunkt an der erfassten Minutenflanke ausrichten und verspätete Übernahmen verwerfen oder kompensieren.

### 4 · Hoch · Parität schließt ungültige Zeiten nicht aus

MyDCF77.cpp:307–454. M, S, Z1/Z2 und drei Paritäten werden geprüft. Die Summenbildung akzeptiert aber etwa die Minuten-Nibbles 0x3C als 42. Tag und Monat null, 31. April, 29. Februar im Normaljahr und Wochentag null sind möglich. Bei Fehler wird auch der zuletzt dekodierte Wert gelöscht.

**Änderung:** In lokalen Variablen dekodieren. BCD-Ziffern, Feldgrenzen, Monatslänge, Schaltjahr und Wochentag 1–7 einschließlich Übereinstimmung mit dem Datum prüfen. Erst danach den vollständigen Datensatz veröffentlichen. Zonenkennung für die Prüfung der Zeitfolge erhalten.

### 5 · Hoch · Drei Stichproben sind keine Garantie für eine korrekte Zeitfolge

DCF77Helper.cpp:32–37,44–74 und Sketch:1848–1858. Bei DCF-Minuten 34, 35, 37 und RTC-Minuten 34, 35, 36 sind die Abweichungen 0 und 1. Beide bestehen die Prüfung. Auch ein wiederholter Wert kann bestehen. Der Ring vergleicht feste Speicherplätze, besitzt weder Gültigkeitszähler noch Altersgrenze und behält Werte über manuelle Änderungen und eigene RTC-Korrekturen hinweg. Eine größere Korrektur kann dadurch die folgenden Bestätigungen vorübergehend verhindern.

**Änderung:** Drei echte, chronologisch geordnete und frische Rahmen verlangen. Anfangs nur aufeinanderfolgende Minuten akzeptieren. Differenz der Funkzeiten mit unabhängig gezählten Sekunden vergleichen, einschließlich Tageswechsel. Für MEZ/MESZ die Zeitfolge in UTC prüfen, die RTC bei Bedarf weiterhin lokal führen. Nach manueller Änderung oder Verlust der Zeitbasis die Folge neu aufbauen. Eine dauerhaft falsch gehende RTC darf eine Erstkorrektur nicht verhindern.

### 6 · Hoch · Fehlerhafte RTC-Lesung kann eine funktionierende Uhr überschreiben

MyRTC.cpp:57–129,144–156 und Sketch:687–707,1848–1865,1990–1995.

- Der erste Vergleich liest nicht initialisierte Variablen. Nur Y1 erhält den Initialwert. Zwei unterschiedliche, jeweils sieben Byte lange Antworten erhöhen retries nicht. Bei dauernd wechselnden Daten bleibt die Schleife unbegrenzt aktiv.
- Die Rückgabe der Registerauswahl wird ignoriert. Nach requestFrom() folgt ein weiteres endTransmission(true) ohne neues beginTransmission(). Schreibfehler werden ebenfalls ignoriert.
- Nach acht kurzen Antworten entstehen Ersatzdaten. 2014 in einem byte wird zu 222. Der Starttest auf Jahr kleiner 15 erkennt diesen Fehler nicht. setup() schreibt selbst nach einem gültigen Lesen immer zurück. Erholt sich der Bus zwischen Lesen und Schreiben, können Ersatzdaten die RTC überschreiben.
- resetSeconds() liest zurück, vergleicht aber das Ergebnis nicht mit der Sollzeit. Bei einem Fehler kann AUTO_JUMP_BLANK trotzdem das Display wecken. Der optionale Sync-Status würde ebenfalls Erfolg melden.

**Änderung:** Jede Transaktion mit Status abschließen, jeden Versuch zählen, gegebenenfalls Wire-Timeout nutzen. Erst nach einem gültigen ersten Datensatz vergleichen. Registerformat inklusive CH-Bit und 12/24-Stunden-Modus prüfen. Letzten gültigen Wert erhalten. Bei Lesefehlern keine Initialzeit schreiben. Nach erfolgreichem Schreiben verifiziert zurücklesen, erst dann Erfolg melden. Fehlt SQW, zusätzlich eine zeitgesteuerte RTC-Abfrage und Fehleranzeige vorsehen (Sketch:600–608,861–870).

### 7 · Mittel · Kalenderfehler an Monatsgrenzen

TimeStamp.cpp:69–87. Die Bedingung `_year / 4` ist ab 2004 immer wahr. Vom 28.02.2026 23:59 bis 01.03.2026 00:00 ergibt die Funktion 1.441 Minuten. Bei gleichen RTC- und Funkdaten kann sich der Fehler im Vergleich aufheben. Bei versetzten Datumsgrenzen fällt er auf. Zusätzlich kann auf AVR das Zwischenprodukt `_year * 365` ab Jahr 90 einen 16-Bit-int überlaufen.

Für 2000–2099 den Rest modulo vier prüfen und mit 365UL rechnen. Zeitdifferenzen vor der Subtraktion in einen ausreichend großen vorzeichenbehafteten Typ umwandeln. Übergänge im Jahr 2000, 2024, 2026, 2090 und die Grenze 2099 gesondert testen.

## Weitere Firmware-Befunde

| Priorität | Fundstelle | Auswirkung und Korrektur |
|---|---|---|
| Hoch | Sketch:369,635–636,784,1827–1836 | PON ist für CLT als −1 definiert. pinMode und digitalWrite erhalten auf AVR Pin 255. Der Core greift zunächst auf Zuordnungstabellen zu. Beide Aufrufe bei fehlendem Pin per Präprozessor ausschließen. Keinen Ersatzpin ohne Schaltplan wählen. |
| Hoch | LDR.cpp:33–40,58–86 | Beim ersten akzeptierten ADC-Wert werden Minimum und Maximum gleich. Arduino map() teilt dann durch null. Wird anfangs kein Wert akzeptiert, bleibt die Ausgabe bei 0 statt mindestens 5 %. Mit definierter Starthelligkeit beginnen und erst bei ausreichender Spanne skalieren. |
| Hoch | Settings.cpp:195–225, Sketch:569,1011–1015 | Nach gültiger Kennung und Version wird fast nur die Sprache geprüft. Helligkeit 255 ergibt Balkenlänge 23. Bei xb=10, yb=10 schreibt der Code auf matrix[-1]. Nutzdaten vor Verwendung validieren, Balken unabhängig begrenzen. Bei erstmaligem Speichern Kennung erst nach den Nutzdaten setzen. |
| Mittel | Sketch:1103–1115, Zahlen.h:125 | Farbwechselrate und Rücksprungzeit lesen sieben Zeilen aus fünfzeiligen Ziffern. Bei Ziffer 9 liegen die letzten zwei Zugriffe hinter der Tabelle. Höhe aus dem Array ableiten und Werte auf die zulässigen Bereiche begrenzen. |
| Mittel | Sketch:564–607,861–870,1940–1961,2157–2159 | Der SQW-Interrupt ändert über Funktionsaufrufe mode, lastMode und fallBackCounter parallel zum Menü. Ein Tick zwischen Flag-Test und Löschen kann verloren gehen. Im Interrupt nur Ticks zählen, im Hauptprogramm atomar abholen. Alle Moduswechsel dort ausführen. |
| Mittel | Sketch:1350–1358,1860–1865,2162–2168 | Ein Neustart mitten in der Nacht verpasst die Ausschaltzeit. Ein Endpunkt um 00:00 deaktiviert die Automatik. Der separate Bereichstest schließt den Beginn aus. Ein gemeinsames halboffenes Intervall mit separatem Aktiv-Flag bei Start, Minutenwechsel und Zeitsprüngen anwenden. Manuelles BLANK separat behandeln. |
| Mittel | Sketch:1322–1330,1432–1443 | Bei mehreren Bluetooth-Befehlen wird nur das letzte Ergebnis verarbeitet. Serial.read() verbraucht ungeprüft ein weiteres Zeichen. Begrenzten, nicht blockierenden Parser verwenden, vollständige Befehle einzeln verarbeiten. Lange Tastendrücke als Zustandswechsel erfassen. |
| Mittel | Modes.h:57, Sketch:1158–1168,1684–1686,1810–1812, Settings.cpp:53,205 | DCF-Invertierung wird aus EEPROM gelesen, die Bedienung ist auskommentiert. Bei invertiertem Modul bleibt die Pause aktiv. Polarität am D9-Signal prüfen, Einstellung wieder zugänglich machen und bei Änderung den Decoder zurücksetzen. |
| Mittel | MyDCF77.cpp:263–271, Sketch:1245–1265,1857–1859 | Optionale Diagnose zeigt vor dem ersten Erfolg die Laufzeit und nach 24 Stunden wieder null. Eigene Anzeige für „noch nie“, Alter sättigen. Fehlerzähler für Rahmenlänge, Pulsbreite, Parität, Kalender, Folge und I²C getrennt führen. |
| Niedrig | Colors.h:18–25, LedDriverNeoPixel.cpp:40,208–212,417–425 | GRBW ist konfiguriert, aber alle Farben werden mit drei Kanälen erzeugt. Weiß nutzt RGB. Falls die weiße LED gewünscht ist, Weißpunkt und Helligkeit am echten Streifen abgleichen. |
| Niedrig | TimeStamp.h:62–70, DCF77Helper.cpp:32–37, Settings.cpp:31–39 | Allein die sechs Helper-Objekte reservieren 102 Byte für Textpuffer. Feste Datensätze und nur bei Bedarf einen gemeinsamen Ausgabepuffer nutzen. Die einmaligen Allokationen belegen RAM, ein fortlaufendes Speicherleck ist damit nicht belegt. |
| Niedrig | Sketch:171–183, README.md, Configuration.h:241–258 | Alle Treiberheader werden eingebunden. Abhängigkeiten und manuelle Bibliotheksänderungen erschweren reproduzierbare Builds. Board, Core und Bibliotheksstände festhalten, inaktive Treiber auch in ihren Übersetzungseinheiten abschirmen, veraltete Konfiguration entfernen. |

**Inaktive Varianten:** Bei EVENTS blockieren die Schleifen in Sketch:884–915 wiederholt bis zum Minutenwechsel. Effects.cpp:31–50 verschiebt Zeichen um einen unbeschränkten, teils vorzeichenlos unterlaufenden Wert. Vor dem Schieben den sichtbaren Bereich prüfen. Mit ALARM ist auf dieser CLT-Belegung kein Lautsprecherpin vorhanden. Andere Treiber, Sprachmasken, Fernbedienungen und optionale Modi wurden nicht als eigene Builds oder vollständig auf ihrer jeweiligen Hardware verifiziert.

## Tests

`sh review/run_tests.sh` unter WSL/Linux (einmalig `sudo apt install g++ gcc-avr avr-libc arduino-core-avr`) baut `review/replay.cpp` mit dem Originalcode von MyDCF77, DCF77Helper, TimeStamp und MyRTC. Geprüft werden Decoder mit Störszenarien, Plausibilitätsprüfung, Kalender, Nachtfenster und RTC-Registerprüfung. `python review/dcf_sim.py` ist eine Python-Nachbildung des Decoders für weitere Störszenarien. Der Host hat andere int-Breiten als ein AVR. Danach baut das Skript die Firmware mit avr-g++ für den ATmega328P (NeoPixel als Platzhalter). Keine Messung an der realen Uhr.

## Abnahme am Gerät

1. D9, D2 und D13 gemeinsam mit einem Logikanalysator aufzeichnen. Jeweils mindestens zehn Minuten mit abgeschalteter Anzeige, statischer Anzeige, Fade und automatischer Helligkeit vergleichen. Zusätzlich Bluetooth und IR betätigen. Rohsignal und vom Decoder erfasste Pulszeiten gegenüberstellen. Bleibt D9 sauber, während die Software Pulse verliert, zuerst das Timing korrigieren.
2. Mit aufgezeichneten Daten alle Startphasen, invertierten Eingang, Glitches, fehlende und doppelte Pulse, Signalverlust und Wiederanlauf prüfen. Kein unvollständiger Rahmen darf die RTC stellen. Nach drei vollständigen konsistenten Minuten soll die Erstübernahme möglich sein.
3. Monatswechsel, Jahreswechsel, beide Zeitumstellungen, manuelles Stellen und Neustart im Nachtfenster prüfen. I²C-Fehler und fehlendes SQW simulieren. Kein unbeabsichtigtes Zurückschreiben, keine Erfolgsmeldung bei Fehler, Bedienung bleibt möglich.
4. EEPROM mit ungültigen Werten, LDR konstant bei 0, 512 und 1023 sowie beide Menüanzeigen mit der Ziffer 9 testen. SRAM-Reserve mit aktivem IR und NeoPixel-Puffer messen.

Das Sollsignal mit 100/200-ms-Marken und der Minutenkennung beschreibt die [PTB in Abschnitt 4.2](https://www.ptb.de/cms/fileadmin/internet/fachabteilungen/abteilung_4/4.4_zeit_und_frequenz/pdf/dcf77.pdf#page=7). Die Zeitangaben zur Ausgabe stammen aus [Adafruit NeoPixel, show()](https://github.com/adafruit/Adafruit_NeoPixel/blob/master/Adafruit_NeoPixel.cpp#L469-L474). Für die AVR-Annahmen siehe [Arduino map()](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/WMath.cpp) und [digitale Pinzugriffe](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring_digital.c).
