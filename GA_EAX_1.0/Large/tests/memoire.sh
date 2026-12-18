#!/bin/bash
# Test de memoire non initialisee : compile les sources du depot avec tests/memoire/remplir.cpp (toute memoire
# de new / new[] remplie d'un motif) et lance trajectoire.sh pour plusieurs motifs. La trajectoire ne doit pas
# dependre du motif : sinon le programme lit de la memoire qu'il n'a jamais ecrite (son resultat depend alors
# de l'etat du tas, donc du binaire).
# Sans option, chaque motif est compare a la reference ; avec des options (non exactes), au premier motif.
# usage : tests/memoire.sh [--motifs "0x01 0xFF 0x5A"] [--instances "att532 d1291 fl1577"] [-- options de jikken]
set -u
ici="$(cd "$(dirname "$0")" && pwd)"; src="$ici/.."
motifs="0x01 0xFF 0x5A"; instances="att532 d1291 fl1577"; opts=()
while [ $# -gt 0 ]; do
  case "$1" in
    --motifs) motifs=$2; shift ;;
    --instances) instances=$2; shift ;;
    --) shift; opts=("$@"); break ;;
    *) echo "argument inconnu : $1"; exit 2 ;;
  esac
  shift
done
mkdir -p "$ici/sorties"
exe="$ici/sorties/memoire.exe"
"$src/build.sh" "$exe" "$ici/memoire/remplir.cpp" || exit 2
echec=0; jeu=nagata; maj=()
if [ ${#opts[@]} -gt 0 ]; then jeu=memoire_tmp; maj=(--maj); trap 'rm -rf "$ici/references/memoire_tmp"' EXIT; fi
for m in $motifs; do
  r=$(MEMOIRE_MOTIF=$m "$ici/trajectoire.sh" "$exe" "${maj[@]}" --jeu $jeu --instances "$instances" -- "${opts[@]}")
  maj=()
  echo "$r" | sed "s/^/motif $m : /" | grep -v "^motif $m : TRAJECTOIRE"
  echo "$r" | tail -1 | grep -q ": OK" || echec=1
done
[ $echec = 0 ] && echo "MEMOIRE : OK" || echo "MEMOIRE : ECHEC"
exit $echec
