/**
 * Settings
 * Die vom Benutzer getaetigten Einstellungen werden hier verwaltet
 * und im EEPROM persistiert.
 *
 * @mc       Arduino/RBBB
 * @autor    Christian Aschoff / caschoff _AT_ mac _DOT_ com
 * @version  1.3
 * @created  23.1.2013
 * @updated  16.2.2015
 *
 * Versionshistorie:
 * V 1.0:  - Erstellt.
 * V 1.1:  - LDR-Modus aufgenommen.
 * V 1.2:  - Brightness aufgenommen.
 *         - EnableAlarm aufgenommen.
 *         - DcfSignalIsInverted aufgenommen.
 *         - TimeShift aufgenommen.
 * V 1.3:  - Unterstuetzung fuer die alte Arduino-IDE (bis 1.0.6) entfernt.
 */
#include "Settings.h"
#include <EEPROM.h>
#include "../display/Renderer.h"

#define SETTINGS_MAGIC_NUMBER 0xCA
#define SETTINGS_VERSION 7

/**
 *  Konstruktor.
 */
Settings::Settings() {
  // um 3 Uhr Display abschalten (Minuten, Stunden, -, -, -, -)
  _nightModeTime[0] = new TimeStamp(0, 3, 0, 0, 0, 0);
  // um 4:30 Uhr Display wieder anschalten (Minuten, Stunden, -, -, -, -)
  _nightModeTime[1] = new TimeStamp(30, 4, 0, 0, 0, 0);
  resetToDefault();

  // Versuche alte Einstellungen zu laden...
  loadFromEEPROM();
}

/**
 * Setzt alle Werte auf Defauleinstellungen zurück
 */
void Settings::resetToDefault() {
  _language = 0; //erste Sprache in Renderer::eLanguage
  _event = 0;
  _renderCornersCw = true;
  _use_ldr = true;
  _brightness = 75;
  _enableAlarm = false;
  _transitionMode = TRANSITION_MODE_NORMAL;
  _dcfSignalIsInverted = false;
  _timeShift = 0;
  _color = color_white;
  _colorChangeRate = 0;
  // um 3 Uhr Display abschalten (Minuten, Stunden, -, -, -, -)
  _nightModeTime[0]->set(0, 3, 0, 0, 0, 0);
  // um 4:30 Uhr Display wieder anschalten (Minuten, Stunden, -, -, -, -)
  _nightModeTime[1]->set(30, 4, 0, 0, 0, 0);

  _jumpToNormalTimeout = 5;
}

/**
 * Die Sprache. Werte siehe Renderer.h
 */
byte Settings::getLanguage() {
  return _language;
}

void Settings::setLanguage(byte language) {
  _language = language;
}

byte Settings::getEvent() {
  return _event;
}

void Settings::setEvent(byte event) {
  _event = event;
}

/**
 * Die Laufrichtung der Eck-LEDs.
 */
boolean Settings::getRenderCornersCw() {
  return _renderCornersCw;
}

void Settings::setRenderCornersCw(boolean cw) {
  _renderCornersCw = cw;
}

/**
 * Der LDR-Modus.
 */
boolean Settings::getUseLdr() {
  return _use_ldr;
}

void Settings::setUseLdr(boolean useLdr) {
  _use_ldr = useLdr;
}

/**
 * Die Helligkeit.
 */
byte Settings::getBrightness() {
  return _brightness;
}

void Settings::setBrightness(byte brightness) {
  _brightness = brightness;
}

/**
 * Die Farbe.
 */

void Settings::setColor(eColors color) {
  _color = color;
}

eColors Settings::getColor() {
  return _color;
}

/**
 * Wecker enablen?
 */
boolean Settings::getEnableAlarm() {
  return _enableAlarm;
}

void Settings::setEnableAlarm(boolean enableAlarm) {
  _enableAlarm = enableAlarm;
}

/**
 * Ist das DCF-Signal invertiert?
 */
boolean Settings::getDcfSignalIsInverted() {
  return _dcfSignalIsInverted;
}

void Settings::setDcfSignalIsInverted(boolean dcfSignalIsInverted) {
  _dcfSignalIsInverted = dcfSignalIsInverted;
}

/**
 * Zeitverschiebung
 */
char Settings::getTimeShift() {
  return _timeShift;
}

/**
 * Automatische Umschaltung zurück auf Uhrzeit
 */
byte Settings::getJumpToNormalTimeout() {
    return _jumpToNormalTimeout;
}

void Settings::setJumpToNormalTimeout(byte jumpToNormalTimeout) {
    _jumpToNormalTimeout = jumpToNormalTimeout;
}

void Settings::setTimeShift(char timeShift) {
  _timeShift = timeShift;
}

byte Settings::getTransitionMode() {
  return _transitionMode;
}
void Settings::setTransitionMode(byte transitionMode) {
  _transitionMode = transitionMode;
}

TimeStamp* Settings::getNightModeTime(bool onTime) {
  return _nightModeTime[onTime];
}

void Settings::setColorChangeRate(byte rate) {
  _colorChangeRate = rate;
}

byte Settings::getColorChangeRate() {
  return _colorChangeRate;
}

/**
 * Die Einstellungen laden. Jeder Wert wird geprueft; ungueltige Werte behalten den Default.
 */
void Settings::loadFromEEPROM() {
  if ((EEPROM.read(0) == SETTINGS_MAGIC_NUMBER) && (EEPROM.read(1) == SETTINGS_VERSION)) {
    // es sind gueltige Einstellungen vorhanden...
    byte v;
    if ((v = EEPROM.read(2)) < LANGUAGE_COUNT) _language = v;
    if ((v = EEPROM.read(3)) <= 1) _renderCornersCw = v;
    if ((v = EEPROM.read(4)) <= 1) _use_ldr = v;
    if (((v = EEPROM.read(5)) >= LDR_MIN_PERCENT) && (v <= LDR_MAX_PERCENT)) _brightness = v;
    if ((v = EEPROM.read(6)) <= 1) _enableAlarm = v;
    if ((v = EEPROM.read(7)) <= 1) _dcfSignalIsInverted = v;
    char shift = (char)EEPROM.read(8);
    if ((shift >= -13) && (shift <= 13)) _timeShift = shift;
    if ((v = EEPROM.read(9)) < TRANSITION_MODE_MAX) _transitionMode = v;
    if ((v = EEPROM.read(10)) <= color_max) _color = (eColors)v;
    if ((v = EEPROM.read(11)) <= 4) _event = v;
    if ((EEPROM.read(12) < 60) && (EEPROM.read(13) < 24)) _nightModeTime[0]->set(EEPROM.read(12), EEPROM.read(13), 0, 0, 0, 0);
    if ((EEPROM.read(14) < 60) && (EEPROM.read(15) < 24)) _nightModeTime[1]->set(EEPROM.read(14), EEPROM.read(15), 0, 0, 0, 0);
    if ((v = EEPROM.read(16)) <= 99) _jumpToNormalTimeout = v;
    if ((v = EEPROM.read(17)) <= 10) _colorChangeRate = v;
  }
}

/**
 * Nur schreiben, wenn sich der Wert geaendert hat (schont das EEPROM).
 */
static void eepromUpdate(int address, byte value) {
  if (EEPROM.read(address) != value) {
    EEPROM.write(address, value);
  }
}

/**
 * Die Einstellungen speichern. Kennung und Version zuletzt, damit ein Abbruch
 * beim ersten Speichern keine halbfertigen Daten als gueltig markiert.
 */
void Settings::saveToEEPROM() {
  eepromUpdate(2, _language);
  eepromUpdate(3, _renderCornersCw);
  eepromUpdate(4, _use_ldr);
  eepromUpdate(5, _brightness);
  eepromUpdate(6, _enableAlarm);
  eepromUpdate(7, _dcfSignalIsInverted);
  eepromUpdate(8, (byte)_timeShift);
  eepromUpdate(9, _transitionMode);
  eepromUpdate(10, _color);
  eepromUpdate(11, _event);
  eepromUpdate(12, _nightModeTime[0]->getMinutes());
  eepromUpdate(13, _nightModeTime[0]->getHours());
  eepromUpdate(14, _nightModeTime[1]->getMinutes());
  eepromUpdate(15, _nightModeTime[1]->getHours());
  eepromUpdate(16, _jumpToNormalTimeout);
  eepromUpdate(17, _colorChangeRate);
  eepromUpdate(1, SETTINGS_VERSION);
  eepromUpdate(0, SETTINGS_MAGIC_NUMBER);
}
