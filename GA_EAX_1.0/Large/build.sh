#!/bin/bash
# Compile jikken.exe (ou le nom donne en argument) avec le g++ MinGW de la machine, en -O3.
# usage : ./build.sh [sortie.exe] [options g++ en plus]
cd "$(dirname "$0")"
CXX=${CXX:-/e/install/mingw64/bin/g++}
out=${1:-jikken.exe}; shift
exec "$CXX" -O3 -o "$out" "$@" main.cpp env.cpp cross.cpp evaluator.cpp indi.cpp rand.cpp kopt.cpp sort.cpp -lm
