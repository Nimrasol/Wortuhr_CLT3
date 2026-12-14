#!/bin/sh
# Host-Tests des DCF-Decoders unter Linux/WSL. Voraussetzung: g++ (sudo apt install g++).
set -e
cd "$(dirname "$0")/.."
mkdir -p review/build
g++ -std=c++11 -O2 -Wall -Ireview -I. -o review/build/replay \
    review/replay.cpp MyDCF77.cpp DCF77Helper.cpp TimeStamp.cpp MyRTC.cpp
./review/build/replay
sh "$(dirname "$0")/avr/build.sh"
EXTRA=-DCLOCK_MODEL=345 sh "$(dirname "$0")/avr/build.sh"
