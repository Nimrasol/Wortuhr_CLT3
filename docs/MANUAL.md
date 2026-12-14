# Firmware Manual: Word Clock CLT 3-50 / CLT 3-45

This manual describes the firmware in this repository: how to build and flash it, how to operate the
clock, how the menus and DCF77 reception work, and how to change the settings in `Configuration.h`.
For a short overview see [README.md](../README.md). The menu diagrams are in
[menu-overview.svg](menu-overview.svg) and [menu-extended.svg](menu-extended.svg).

Contents

1. [Hardware](#1-hardware)
2. [Building and flashing](#2-building-and-flashing)
3. [First start](#3-first-start)
4. [Operating the clock](#4-operating-the-clock)
5. [Extended menu](#5-extended-menu)
6. [Night mode](#6-night-mode)
7. [DCF77 time signal](#7-dcf77-time-signal)
8. [Remote control](#8-remote-control)
9. [Configuration reference](#9-configuration-reference)
10. [Releases and versions](#10-releases-and-versions)
11. [Tests](#11-tests)
12. [Troubleshooting](#12-troubleshooting)
13. [Source files](#13-source-files)

---

## 1. Hardware

The firmware runs on an ATmega328P (Arduino Uno compatible, 16 MHz) on the CLT board.

![Firmware architecture: hardware inputs and outputs around the software modules](diagram-architecture.svg)

*Figure 1. Hardware around the ATmega328P and the software modules inside it. Arrows show the main data
flow, not every function call. The loop() reads the inputs, calls the mode state machine, and writes
the result through the renderer and LED driver.*

| Part | Pin | Notes |
|---|---|---|
| NeoPixel strip, SK6812 RGBW, 115 LEDs | D13 | 110 letter LEDs, 4 corner LEDs (minutes), 1 alarm LED |
| DCF77 receiver output | D9 | Do not use `analogWrite()` on D9 |
| DCF77 status LED | D8 | Enabled by `ENABLE_DCF_LED` |
| DS1307 SQW output (1 Hz interrupt) | D2 | |
| SQW status LED | D4 | Enabled by `ENABLE_SQW_LED` |
| DS1307 SDA / SCL | A4 / A5 | Real-time clock (RTC) |
| IR receiver | D10 | Do not use `analogWrite()` on D10 |
| Light sensor (LDR, inverted) | A3 | Only used when enabled in the menu |
| Buttons Mode / M+ / H+ (active high) | D7 / D5 / D6 | |
| Bluetooth module (serial) | RX / TX, 57600 baud | Optional remote control |

The DCF77 decoder uses Timer1 as its time base; the IR receiver uses Timer2.

## 2. Building and flashing

1. Install the Arduino IDE. Select the board **Arduino Uno**.
2. Install the library **Adafruit NeoPixel** with the Library Manager.
3. Open `Wortuhr_CLT3.ino`. The folder must have the same name, `Wortuhr_CLT3`; `git clone` does this.
   A ZIP download from GitHub unpacks to `Wortuhr_CLT3-main`: rename that folder first.
4. Set the clock model and any other switches in `Configuration.h` (see section 9).
5. Upload.

### Choosing the clock model

Both models use the same board, pins, LED type, RTC, receiver and remote control. They differ only in
the order of the LED strip behind the letters:

| Model | `CLOCK_MODEL` | LED strip order |
|---|---|---|
| CLT 3-50 | `350` (default) | Row by row, 11 LEDs per row, snake pattern |
| CLT 3-45 | `345` | Column by column, 10 LEDs per column, snake pattern; corner LEDs at other strip positions |

```cpp
#define CLOCK_MODEL 345   // 350 = CLT 3-50, 345 = CLT 3-45
```

Any other value stops the build with an error. The serial output at startup shows the model and version,
for example `CLT 3-45 v1.0.3` (`dev` for a local build).

After the first upload, check that the time words light up correctly and that one more corner LED lights
up each minute between two 5-minute steps. If the wrong letters light up, the wrong model is set.
The settings in EEPROM are the same for both models, so switching the model keeps them.

The firmware uses about 86 % of the flash memory. To free space, disable languages you do not need
(`ENABLE_LANGUAGE_*`). After changing `ENABLE_LANGUAGE_*`, choose the language
again in the menu: the stored language is a number, and the numbers shift when languages are removed.

## 3. First start

- The LED colour test runs for 8 seconds after power-on (`LED_TEST_INTRO_ENABLED`).
- The clock shows the time from the RTC. Until the first DCF77 synchronisation, the time may be wrong;
  set it by hand (section 5, time setting) or wait for DCF77 reception.
- The clock synchronises with DCF77 automatically (section 7).

## 4. Operating the clock

### Buttons

| Input | Action |
|---|---|
| **Mode** | Next display mode: time, seconds, brightness (skipped when the light sensor is on), display off |
| **M+ / H+** | Change the value shown in the current mode |
| **M+ and H+ together**, in time mode | Switch to night mode now (only inside the night window) |
| **M+ and H+ together**, display off | Open the extended menu |
| **M+ and H+ held for 5 s**, display off | Reset all settings to their defaults |

### Display modes

| Mode | What is shown | Leaves automatically |
|---|---|---|
| Time | The time in words, 5-minute steps; corner LEDs show the minutes in between | No |
| Seconds | Two-digit seconds | After the return delay `FB` |
| Brightness | A bar with 0–9 steps; M+ / H+ change the brightness | After the return delay `FB` |
| Display off | Nothing; the LED strip is switched off | No |

The return delay `FB` (seconds until the clock returns to the time display) is set in the extended
menu. The value 0 means "never".

### How a button press reaches the LEDs

![Pressing Mode: from button to LEDs](diagram-button-sequence.svg)

*Figure 2. One pass of loop(). The mode changes in modePressed(); the drawing and the LED update happen
in the same pass, so the display changes within one loop cycle.*

### Menu structure

The diagrams are in [menu-overview.svg](menu-overview.svg) (standard modes, night mode, reset) and
[menu-extended.svg](menu-extended.svg) (extended menu in firmware order).

## 5. Extended menu

Open the extended menu with **M+ and H+** while the display is off. **Mode** moves to the next item;
**M+ / H+** change the value. After the last item, **Mode** returns to the time display.

| Display | Setting |
|---|---|
| `A` / `M` | Brightness automatic (light sensor) or manual |
| `TM` + `NO` / `FD` / `MX` / `SD` | Transition at the minute change: none, fade, matrix, slide |
| `C` or `CC` + number | Colour, or colour change mode |
| `CR` + number | Speed of the colour change |
| `DE`, `CH`, `EN`, … | Language and dialect |
| Time in words | Set the time: H+ hours, M+ minutes |
| `NO` / `FF` | Night mode: display off at (H+ hours, M+ in 5-minute steps) |
| `N` / `ON` | Night mode: display on at |
| `FB` + number | Return delay in seconds (0 = never) |
| `OK` / `DC` / `DI` + number | DCF77 reception (section 7) |

Optional items appear only when enabled in `Configuration.h`: date, corner direction, time shift,
LED test, DCF77 sync age, alarm and events.

## 6. Night mode

Between the off time and the on time the display is dark. This also improves DCF77 reception.

- The clock enters night mode automatically when the night window starts, from any display mode except
  "display off".
- **M+ and H+** in time mode enter night mode immediately, but only inside the night window.
- **Mode** leaves night mode and returns to the previous mode. The clock also leaves night mode at the
  end of the window.
- Setting the on and off times to the same value disables night mode.
- A display that was switched off by hand stays off until it is switched on by hand.

## 7. DCF77 time signal

The decoder measures each pulse (100 ms = 0, 200 ms = 1) and the gap between pulses (1 s, or 2 s at the
start of a minute). A sliding 32 ms majority filter removes short spikes, for example from dimmed LEDs.
A telegram counts only with exactly 59 bits, correct parity and a valid date. The clock is set when three
telegrams agree with each other and with the elapsed time.

### Reception menu (last item of the extended menu)

- **Top:** `OK` = valid telegram in the last 3 minutes. Otherwise `DC` (normal signal) or `DI` (inverted signal).
  Press M+ or H+ to switch the polarity.
- **Bottom:** reception quality, 0–99 %.
- **Corner LEDs:** light while a pulse is received. One short flash per second is good. Always on means
  the wrong polarity. Flickering means interference.

If reception is only bad while the LEDs are dimmed, the interference reaches the receiver itself. Move
the antenna away from the LED strip or filter the receiver's power supply.

![DCF77 telegram to RTC](diagram-dcf-sequence.svg)

*Figure 3. What happens when the decoder completes a telegram. The clock is only set when
DCF77Helper confirms the sample. The display wake-up happens only on the first sync.*

With `AUTO_JUMP_BLANK`, a display that was switched off by hand turns on again at the first successful
synchronisation (after power-on, or after 10 minutes without one), never inside the night window.

## 8. Remote control

- **IR:** the CLT infrared remote. Without an IR receiver, define `REMOTE_NO_REMOTE`.
- **Bluetooth:** a serial Bluetooth module (`REMOTE_BLUETOOTH`, 57600 baud) can send the same codes as
  decimal numbers, one number per line.

## 9. Configuration reference

All switches are in `Configuration.h`. Changing a switch needs a new upload. Settings stored in EEPROM
(time, colours, night window and similar) are kept.

| Switch | Meaning |
|---|---|
| `CLOCK_MODEL` | `350` = CLT 3-50, `345` = CLT 3-45 |
| `ENABLE_LANGUAGE_*` | Languages selectable in the menu |
| `DS1307` / `DS3231` | RTC type |
| `REMOTE_NO_REMOTE`, `REMOTE_BLUETOOTH` | Remote control options |
| `AUTO_JUMP_BLANK`, `AUTO_JUMP_BLANK_GAP_MINUTES` | Wake the display on DCF77 synchronisation (default gap 10 minutes) |
| `MYDCF77_FILTER_MS`, `MYDCF77_PULSE_*` | DCF77 filter and pulse limits |
| `MYDCF77_USE_TIMER1` | Timer1 as DCF77 time base |
| `DCF77HELPER_*` | How many telegrams must agree before the clock is set |
| `LED_TEST_INTRO_ENABLED` | Colour test for 8 seconds after power-on |
| `ENABLE_DCF_LED`, `ENABLE_SQW_LED` | Status LEDs on D8 and D4 |
| `ALARM`, `EVENTS`, `USE_STD_MODE_DATE`, `USE_EXT_MODE_*` | Optional features, disabled by default |

## 10. Releases and versions

The workflow `.github/workflows/build.yml` builds both models with `arduino-cli` on every push to `main` that changes the firmware
(changes only to `docs/` or `*.md` files build nothing).

- Each such push gets the next version, for example `v1.0.0`, then `v1.0.1`. The workflow creates the git tag
  and writes the version into `Version.h`.
- Each release contains one HEX file per model, for example `CLT3-50_v1.0.3.hex` and
  `CLT3-45_v1.0.3.hex`, plus the same files with a fixed name (`CLT3-50.hex`, `CLT3-45.hex`).
  The latest stable one: [CLT3-50.hex](https://github.com/Nimrasol/Wortuhr_CLT3/releases/latest/download/CLT3-50.hex),
  [CLT3-45.hex](https://github.com/Nimrasol/Wortuhr_CLT3/releases/latest/download/CLT3-45.hex).
  How to flash them with XLoader or avrdude: [README](../README.md#download-and-flash).
- Every new release is a **pre-release**. It becomes stable by hand: in GitHub, open
  **Actions > Build firmware > Run workflow** and enter the tag, or run
  `gh release edit v1.0.3 --prerelease=false --latest`.
- For a new minor or major version, push a tag such as `v1.1.0` by hand. The next push continues with
  `v1.1.1`.

## 11. Tests

On Linux or WSL:

```sh
sudo apt install g++ gcc-avr avr-libc arduino-core-avr
sh test/run_tests.sh
```

- `test/replay.cpp`: host test of the DCF77 decoder, plausibility check, calendar, night window and RTC
  register check, with noise, dimmed LEDs, missing pulses and invalid telegrams.
- `test/avr/build.sh`: builds for the ATmega328P with avr-g++ and prints flash and RAM use. The NeoPixel
  library is a stub there, so the real firmware is about 1 KB larger. `run_tests.sh` builds both models.
- `test/dcf_sim.py`: Python model of the decoder for more noise scenarios (`python3 test/dcf_sim.py`).

## 12. Troubleshooting

| Symptom | Likely cause and action |
|---|---|
| Wrong letters light up | Wrong `CLOCK_MODEL`. Set the model and upload again. |
| Time is wrong after power-on | No DCF77 telegram yet. Check reception (section 7), or set the time in the extended menu. |
| `DI` in the reception menu | The signal is inverted. Press M+ or H+ to switch the polarity. |
| Corner LEDs always on during reception | Wrong polarity, as above. |
| Flickering corner LEDs, poor quality | Interference from the LED strip. Move the antenna or filter the receiver's supply. |
| Display stays dark | It was switched off by hand. Press Mode, or wait for DCF77 synchronisation if `AUTO_JUMP_BLANK` is on. |
| Display dark at night | Night window is active. Adjust `NO FF` / `N ON` in the extended menu, or set both to the same value to disable. |
| Settings lost | Reset by holding M+ and H+ for 5 s with the display off. All settings return to their defaults. |

## 13. Source files

![Source file structure](diagram-module-tree.svg)

*Figure 4. The main source files grouped by function. Lines show grouping, not calls. The optional and test files are grouped at the end.*

```text
Wortuhr_CLT3.ino      main program: pins, modes, menu, buttons, remote control
Configuration.h       compile-time settings (clock model, languages, DCF77, light sensor, ...)
Version.h             firmware version (set by the build workflow)
src/
  core/               modes, settings stored in EEPROM, debug output
  time/               real-time clock, time calculations, DCF77 decoder and plausibility check
  display/            NeoPixel driver, LED map, word renderer, transitions, colours, letters, digits
    words/            word layout of each language (Woerter_*.h)
  input/              buttons, light sensor, IR receiver, remote control codes
  extras/             optional features: alarm, events, effects (disabled by default)
test/                 host tests, build check, decoder simulation
  stubs/              Arduino, Wire and EEPROM stand-ins for the host tests
  avr/                avr-g++ build check
docs/                 manual, diagrams, photos, change log (CODE_REVIEW.md)
.github/workflows/    build and release workflow
```

The Arduino IDE compiles everything in `src/` automatically. `Wortuhr_CLT3.ino` and `Configuration.h`
stay in the top folder.
