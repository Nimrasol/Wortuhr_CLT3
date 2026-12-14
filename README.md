# Word Clock CLT 3-50 / CLT 3-45 (Qlockthree firmware)

Firmware for a word clock built on the CLT board. An ATmega328P drives a NeoPixel strip
behind a letter matrix and shows the time in words, in 5-minute steps. The four corner LEDs
show the minutes in between. The time comes from a DS1307 real-time clock (RTC) and is set
automatically by the DCF77 radio time signal.

Based on the Qlockthree firmware by Christian Aschoff, Andreas Mueller and Manuel Bracher.
Reworked in 2026: new DCF77 decoder, DCF77 reception menu, safer RTC and settings handling,
host tests. Support for other boards and LED types was removed. Change log: [docs/CODE_REVIEW.md](docs/CODE_REVIEW.md).

> **📘 Full manual:** [docs/MANUAL.md](docs/MANUAL.md) describes hardware, build and flashing, operation,
> the menus, DCF77 reception, configuration, troubleshooting and the source structure, with diagrams.

The same firmware runs on the **CLT 3-50** and the **CLT 3-45**. Choose the model before you build,
see [Choosing the clock model](#choosing-the-clock-model).

## Download and flash

Ready-built firmware of the latest stable release (no Arduino IDE needed):

| Clock | Firmware |
|---|---|
| CLT 3-50 | [CLT3-50.hex](https://github.com/Nimrasol/Wortuhr_CLT3/releases/latest/download/CLT3-50.hex) |
| CLT 3-45 | [CLT3-45.hex](https://github.com/Nimrasol/Wortuhr_CLT3/releases/latest/download/CLT3-45.hex) |

Older versions and pre-releases: [all releases](https://github.com/Nimrasol/Wortuhr_CLT3/releases).
Take the file for your clock: the two models wire their LEDs differently, so the wrong file lights the wrong letters.

**Flash with XLoader (Windows)** – XLoader is part of the manufacturer's firmware package:

1. Connect the clock to the PC with its USB cable and note the COM port (Device Manager > Ports).
2. Start `XLoader.exe`. Hex file: the downloaded `.hex`. Device: **Uno(ATmega328)**. COM port: the one
   from step 1. Baud rate: 115200 (set by the device).
3. Click **Upload**. After a few seconds XLoader shows the number of bytes written; the clock restarts.

**Flash with avrdude (Windows, Linux, macOS)** – avrdude comes with the Arduino IDE or as a package:

```sh
avrdude -p atmega328p -c arduino -P COM3 -b 115200 -D -U flash:w:CLT3-50.hex:i
```

Use your port instead of `COM3` (Linux: `/dev/ttyUSB0`, macOS: `/dev/cu.usbserial-...`) and the file of your clock.

If the upload stops with a timeout or "not in sync":

- Try 57600 baud (XLoader device **Duemilanove/Nano(ATmega328)**, avrdude `-b 57600`): older boards
  have the older bootloader.
- The Bluetooth module shares the serial line with USB. If it still fails, unplug the Bluetooth module
  while flashing.

Flashing keeps the settings in EEPROM (colour, language, night times, ...). After the restart the clock shows the
time, and the serial monitor (57600 baud) shows the version, for example `Version: CLT 3-50 v1.0.8`.

## Hardware

The CLT 3-50 and CLT 3-45 clocks are sold by [Leuchtbildshop](https://www.leuchtbildshop.net/).

![Front view of the clock: lit letter cells, controller board at the left edge](docs/hardware-front.jpg)

![Top view of the clock with the controller board and the DCF77 receiver](docs/hardware-top.jpg)

What the photos show:

- **Letter matrix:** 11 × 10 cells with one RGBW LED each (110 pixels, 0–109). This is the grid the firmware drives.
- **Corner modules:** four LEDs, one per corner, for the minutes between the 5-minute steps (pixels 110–113).
- **DCF77 receiver:** the module at the top edge labelled "DCF", with its status LED on D8.
- **Controller board:** the CLT board at the left edge, with the ATmega328P, the buttons and the light sensor. The DS1307, IR and Bluetooth parts are on this board; the photos do not show them clearly enough to name each one.
- **Power:** the DC connector at the bottom edge.

**Firmware fit:** The firmware is built for this layout. `src/display/LedDriverNeoPixel.cpp` defines 115 pixels (110 letter LEDs, 4 corner LEDs, 1 alarm LED at pixel 114), the strip is driven as RGBW (`NEO_GRBW`), and the DCF77 and SQW status LEDs are enabled. The photos match the 110-LED matrix and the four corner LEDs. The alarm LED (pixel 114) is not clearly visible in the photos, so the photos alone do not confirm that LED. The firmware default is `CLOCK_MODEL 350` (CLT 3-50); the photos do not show whether the clock is a 3-50 or a 3-45.

| Part | Pin |
|---|---|
| NeoPixel strip (SK6812 GRBW, 115 LEDs) | D13 |
| DCF77 receiver output | D9 |
| DCF77 status LED | D8 |
| DS1307 SQW output (1 Hz interrupt) | D2 |
| SQW status LED | D4 |
| DS1307 SDA / SCL | A4 / A5 |
| IR receiver | D10 |
| Light sensor (LDR, inverted) | A3 |
| Buttons Mode / M+ / H+ (active high) | D7 / D5 / D6 |
| Bluetooth module (serial) | RX / TX, 57600 baud |

The DCF77 decoder uses Timer1 as its time base (`MYDCF77_USE_TIMER1`); the IR receiver uses Timer2.
Do not use `analogWrite()` on D9 or D10.

## Build

1. Arduino IDE, board **Arduino Uno** (ATmega328P, 16 MHz).
2. Install the library **Adafruit NeoPixel** with the Library Manager. Wire and EEPROM come with the core.
   The releases are built with Arduino AVR core 1.8.8 and Adafruit NeoPixel 1.16.0.
3. Open `Wortuhr_CLT3.ino`. The folder must have the same name, `Wortuhr_CLT3`; `git clone` does this.
   A ZIP download from GitHub unpacks to `Wortuhr_CLT3-main`: rename that folder first.
4. Choose the clock model in `Configuration.h` (see below) and check the other settings.
5. Upload.

### Choosing the clock model

Both models use the same board, pins, LED type (SK6812 RGBW, 115 LEDs), RTC, receiver and remote control.
They differ only in how the LED strip is laid behind the letters:

| Model | `CLOCK_MODEL` | LED strip order |
|---|---|---|
| CLT 3-50 | `350` (default) | Row by row (11 LEDs per row), snake pattern |
| CLT 3-45 | `345` | Column by column (10 LEDs per column), snake pattern; corner LEDs at other strip positions |

In `Configuration.h`, set the line to your model:

```cpp
#define CLOCK_MODEL 345   // 350 = CLT 3-50, 345 = CLT 3-45
```

Any other value stops the build with an error. The serial output at startup shows the model in the
firmware version, for example `CLT 3-45 v1.0.3` (`dev` for a local build).

Check after the first upload: the time words must light up correctly, and between two 5-minute
steps one more corner LED must light up each minute. If other letters light up, the wrong model is set.

The settings in EEPROM are the same for both models, so you can switch the model without losing them.

The firmware uses about 86 % of the flash memory. To free space, disable the languages you do not need
(`ENABLE_LANGUAGE_*` in `Configuration.h`). After changing `ENABLE_LANGUAGE_*`, choose the language
again in the menu: the stored language is a number, and the numbers shift when languages are removed.

## Releases

The workflow `.github/workflows/build.yml` builds the firmware for both models with `arduino-cli`
on every push to `main` that changes the firmware (changes only to `docs/` or `*.md` files build nothing):

- Each such push gets the next version: the first is `v1.0.0`, then `v1.0.1`, `v1.0.2`, and so on.
  The workflow creates the git tag and writes the version into the firmware (`Version.h`).
- The release contains the HEX file of each model twice: with the version in the name (`CLT3-50_v1.0.3.hex`)
  and with a fixed name (`CLT3-50.hex`) for the download links above.
  How to flash: [Download and flash](#download-and-flash).
- Every new release is a **pre-release**. It becomes stable only by hand: on GitHub open
  **Actions > Build firmware > Run workflow** and enter the tag, or run
  `gh release edit v1.0.3 --prerelease=false --latest`.
- For a new minor or major version, push a tag such as `v1.1.0` by hand. The next push then continues
  with `v1.1.1`.

## Operation

**Buttons**

- **Mode:** next display mode: time, seconds, brightness (skipped when the light sensor is on), display off.
- **M+ / H+:** change the value shown in the current mode.
- **M+ and H+ together:**
  - in time mode: switch to night mode now (only inside the night window);
  - with the display off: open the extended menu;
  - with the display off, held for 5 s: reset all settings to their defaults.

**Menu structure**

![Menu overview: standard modes, night mode, reset and the entry to the extended menu](docs/menu-overview.svg)

Extended menu (Mode = next item, M+ / H+ = change value; dashed = optional):

![Extended menu in firmware order](docs/menu-extended.svg)

Optional modes (date, corner direction, time shift, LED test, DCF77 sync age, alarm, events) appear
only when they are switched on in `Configuration.h`. In the night menus, the first M+ or H+ shows the
set time; further presses change it.

**Extended menu** (Mode moves to the next item)

| Display | Setting |
|---|---|
| `A` / `M` | Brightness automatic (light sensor) or manual |
| `TM` + `NO` / `FD` / `MX` / `SD` | Transition at the minute change: none, fade, matrix, slide |
| `C` or `CC` + number | Colour, or colour change mode |
| `CR` + number | Speed of the colour change |
| `DE`, `CH`, `EN`, … | Language and dialect |
| time in words | Set the time (H+ hours, M+ minutes) |
| `NO` / `FF` | Night mode: display off at (H+ hours, M+ 5 minutes) |
| `N` / `ON` | Night mode: display on at |
| `FB` + number | Seconds until the clock returns to the time display (0 = never) |
| `OK` / `DC` / `DI` + number | DCF77 reception, see below |

**Remote control:** the CLT IR remote. A Bluetooth app can send the same codes as decimal numbers,
one number per line.

**Night mode:** between the off time and the on time the display is dark. This also improves DCF77
reception. Setting both times to the same value disables night mode. A display that was switched off
by hand stays off until it is switched on by hand.

## DCF77 reception

The decoder measures the length of each pulse (100 ms = 0, 200 ms = 1) and the time between pulses
(1 s, 2 s at the start of a minute). A sliding 32 ms majority filter removes short spikes, for example
from dimmed LEDs. A telegram counts only with exactly 59 bits, correct parity and a valid date.
The clock is set when three telegrams agree with each other and with the elapsed time.

**Reception menu** (last item of the extended menu):

- **Top:** `OK` = valid telegram in the last 3 minutes. Otherwise `DC` (normal signal) or `DI` (inverted signal).
- **Bottom:** reception quality, 0–99 %.
- **Corners:** light up while a pulse is received. One short flash per second: good.
  Always on: wrong polarity; press M+ or H+ to switch it. Flickering: interference.

If reception is bad only while the LEDs are dimmed, the interference reaches the receiver itself:
move the antenna away from the LED strip or filter the receiver's power supply.

With `AUTO_JUMP_BLANK`, a display that was switched off by hand turns on again at the first
successful synchronisation (after power-on, or after 10 minutes without one), never inside the night window.

## Configuration

All switches are in `Configuration.h`. The most important ones:

| Switch | Meaning |
|---|---|
| `ENABLE_LANGUAGE_*` | Languages selectable in the menu |
| `CLOCK_MODEL` | Clock model: `350` = CLT 3-50, `345` = CLT 3-45 |
| `DS1307` / `DS3231` | RTC type |
| `REMOTE_NO_REMOTE`, `REMOTE_BLUETOOTH` | Remote control options |
| `AUTO_JUMP_BLANK`, `AUTO_JUMP_BLANK_GAP_MINUTES` | Wake the display on DCF77 synchronisation |
| `MYDCF77_FILTER_MS`, `MYDCF77_PULSE_*` | DCF77 filter and pulse limits |
| `MYDCF77_USE_TIMER1` | Timer1 as DCF77 time base (keeps counting while the LEDs update) |
| `DCF77HELPER_*` | How many telegrams must agree before the clock is set |
| `LED_TEST_INTRO_ENABLED` | Colour test for 8 s after power-on |

## Tests

On Linux or WSL:

```sh
sudo apt install g++ gcc-avr avr-libc arduino-core-avr
sh test/run_tests.sh
```

- `test/replay.cpp`: host test with the original code of the DCF77 decoder, the plausibility check,
  the calendar, the night window, the RTC register check and the light sensor scaling. It simulates noise, dimmed LEDs,
  missing pulses and invalid telegrams.
- `test/ledmap_test.cpp`: checks for both clock models that every letter, corner and the alarm LED
  has its own LED in the strip (`src/display/LedMap.h`).
- The build workflow runs these host tests before every release (`NO_AVR=1 sh test/run_tests.sh`).
- `test/avr/build.sh`: builds the firmware with avr-g++ for the ATmega328P and prints flash and RAM use.
  The NeoPixel library is only a stub there, so the real firmware is about 1 KB larger.
  `run_tests.sh` builds it twice: once for the CLT 3-50 and once with `CLOCK_MODEL=345`.
- `test/dcf_sim.py`: Python model of the decoder for more noise scenarios (`python3 test/dcf_sim.py`).

## Files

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
