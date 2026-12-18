#!/bin/bash
# Compile jikken.exe (ou le nom donne en argument) avec g++ (variable CXX), en -O3 et C++17 (std::filesystem).
# usage : ./build.sh [sortie.exe] [options g++ en plus]
cd "$(dirname "$0")"
CXX=${CXX:-g++}
out=${1:-jikken.exe}; shift
exec "$CXX" -std=gnu++17 -O3 -o "$out" "$@" main.cpp env.cpp cross.cpp evaluator.cpp indi.cpp rand.cpp kopt.cpp sort.cpp -lm
