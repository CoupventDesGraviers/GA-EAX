#!/bin/bash
# Compile et lance les tests unitaires de tests/unitaires contre les sources du fork.
# usage : tests/unitaires/lancer.sh
ici="$(cd "$(dirname "$0")" && pwd)"; src="$ici/../.."
CXX=${CXX:-g++}
mkdir -p "$ici/../sorties"
srcs=(); for f in "$src"/*.cpp; do [ "$(basename "$f")" = main.cpp ] || srcs+=("$f"); done
petites=(); for f in "$src"/tests/instances/*.tsp; do
  case "$(basename "$f")" in rl11849.tsp|usa13509.tsp|d18512.tsp|pla33810.tsp) ;; *) petites+=("$f") ;; esac
done
echec=0
for t in "$ici"/*.cpp; do
  n=$(basename "$t" .cpp); exe="$ici/../sorties/u_$n.exe"
  if ! "$CXX" -std=gnu++17 -O2 -o "$exe" "$t" "${srcs[@]}" -lm 2> "$ici/../sorties/u_$n.cerr"; then echo "$n : NE COMPILE PAS"; echec=1; continue; fi
  if "$exe" "$src/tests/instances/d1291.tsp" "${petites[@]}" > "$ici/../sorties/u_$n.log" 2>&1; then echo "$n : OK"
  else echo "$n : ECHEC (code $?)"; cat "$ici/../sorties/u_$n.log"; echec=1; fi
done
exit $echec
