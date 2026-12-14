#!/bin/sh
# Host-Tests unter Linux/WSL. Voraussetzung: g++ (sudo apt install g++).
# Danach Build-Check beider Modelle mit avr-g++; mit NO_AVR=1 nur die Host-Tests (so laeuft es in der CI).
set -e
cd "$(dirname "$0")/.."
mkdir -p review/build
g++ -std=c++11 -O2 -Wall -Ireview -I. -o review/build/replay \
    review/replay.cpp MyDCF77.cpp DCF77Helper.cpp TimeStamp.cpp MyRTC.cpp LDR.cpp Settings.cpp
./review/build/replay
for model in 350 345; do
  g++ -std=c++11 -Wall -Ireview -I. -DCLOCK_MODEL=$model -o review/build/ledmap_$model review/ledmap_test.cpp
  ./review/build/ledmap_$model
done
[ -n "$NO_AVR" ] && exit 0
sh review/avr/build.sh
EXTRA=-DCLOCK_MODEL=345 sh review/avr/build.sh
