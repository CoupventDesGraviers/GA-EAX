#!/bin/bash
# Compile et lance les tests unitaires de tests/unitaires contre les sources du fork.
# usage : tests/unitaires/lancer.sh
ici="$(cd "$(dirname "$0")" && pwd)"; src="$ici/../.."
CXX=${CXX:-/e/install/mingw64/bin/g++}
mkdir -p "$ici/../sorties"
srcs=$(ls "$src"/*.cpp | grep -v main.cpp)
echec=0
for t in "$ici"/*.cpp; do
  n=$(basename "$t" .cpp); exe="$ici/../sorties/u_$n.exe"
  if ! "$CXX" -O2 -o "$exe" "$t" $srcs -lm 2> "$ici/../sorties/u_$n.cerr"; then echo "$n : NE COMPILE PAS"; echec=1; continue; fi
  if "$exe" "$src/tests/instances/d1291.tsp" $(ls "$src"/tests/instances/*.tsp | grep -v -E "rl11849|usa13509|d18512|pla33810") > "$ici/../sorties/u_$n.log" 2>&1; then echo "$n : OK"
  else echo "$n : ECHEC (code $?)"; cat "$ici/../sorties/u_$n.log"; echec=1; fi
done
exit $echec
