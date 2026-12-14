#!/bin/sh
# Compile-Check der Firmware mit avr-g++ und Arduino-Core (Ubuntu-Pakete), Bibliotheken als Stubs.
# Voraussetzung (Ubuntu/WSL): sudo apt install gcc-avr avr-libc arduino-core-avr
# Aufruf: [EXTRA=-DCLOCK_MODEL=345] sh test/avr/build.sh   (Adafruit_NeoPixel ist nur ein Platzhalter: echte Firmware ca. 1 KB groesser)
set -e
SRC=$(cd "$(dirname "$0")/../.." && pwd)
STUB=$SRC/test/avr
W=$SRC/test/build/avr; rm -rf $W; mkdir -p $W/obj
A=/usr/share/arduino/hardware/arduino/avr
CORE=$A/cores/arduino; VAR=$A/variants/standard
FL="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10819 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR -Os -ffunction-sections -fdata-sections -w $EXTRA"
INC="-I$CORE -I$VAR -I$A/libraries/Wire/src -I$A/libraries/Wire/src/utility -I$A/libraries/EEPROM/src -I$A/libraries/SPI/src -I$STUB -I$SRC"
python3 $STUB/mkproto.py $SRC/Wortuhr_CLT3.ino $W/sketch.cpp
n=0
for f in $CORE/*.c $A/libraries/Wire/src/utility/*.c; do avr-gcc $FL $INC -c $f -o $W/obj/c$n.o; n=$((n+1)); done
for f in $CORE/*.cpp $A/libraries/Wire/src/*.cpp $A/libraries/SPI/src/*.cpp; do avr-g++ -std=gnu++11 -fno-exceptions -fno-threadsafe-statics $FL $INC -c $f -o $W/obj/p$n.o; n=$((n+1)); done
avr-gcc $FL -x assembler-with-cpp $INC -c $CORE/wiring_pulse.S -o $W/obj/s.o 2>/dev/null || true
FAIL=0
for f in $(find $SRC/src -name "*.cpp") $W/sketch.cpp; do
  b=$(basename $f .cpp)
  if ! avr-g++ -std=gnu++11 -fno-exceptions -fno-threadsafe-statics $FL -Wall -Wno-unused $INC -c $f -o $W/obj/u_$b.o 2> $W/obj/u_$b.err; then echo "ERROR in $b:"; grep -E "error" $W/obj/u_$b.err | head -20; FAIL=1; fi
done
[ $FAIL = 0 ] || exit 1
avr-gcc-ar rcs $W/core.a $W/obj/c*.o $W/obj/p*.o $W/obj/s.o
avr-gcc -mmcu=atmega328p -Os -Wl,--gc-sections -o $W/fw.elf $W/obj/u_*.o $W/core.a -lm
for f in $W/obj/u_*.err; do [ -s $f ] && { echo "== $(basename $f .err)"; grep -A2 "warning" $f | head -12; }; done; true
avr-size -A $W/fw.elf | awk '/^\.text|^\.data|^\.bss/ {s[$1]=$2} END {printf "Flash: %d von 32256 Byte, RAM statisch: %d von 2048 Byte\n", s[".text"]+s[".data"], s[".data"]+s[".bss"]}'
