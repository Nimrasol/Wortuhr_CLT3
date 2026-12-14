#!/bin/sh
# Host-Tests unter Linux/WSL. Voraussetzung: g++ (sudo apt install g++).
# Danach Build-Check beider Modelle mit avr-g++; mit NO_AVR=1 nur die Host-Tests (so laeuft es in der CI).
set -e
cd "$(dirname "$0")/.."
mkdir -p test/build
g++ -std=c++11 -O2 -Wall -Itest/stubs -o test/build/replay test/replay.cpp \
    src/time/MyDCF77.cpp src/time/DCF77Helper.cpp src/time/TimeStamp.cpp src/time/MyRTC.cpp \
    src/input/LDR.cpp src/core/Settings.cpp
./test/build/replay
for model in 350 345; do
  g++ -std=c++11 -Wall -Itest/stubs -DCLOCK_MODEL=$model -o test/build/ledmap_$model test/ledmap_test.cpp
  ./test/build/ledmap_$model
done
[ -n "$NO_AVR" ] && exit 0
sh test/avr/build.sh
EXTRA=-DCLOCK_MODEL=345 sh test/avr/build.sh
