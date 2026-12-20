#!/bin/bash
# Test de trajectoire : un changement exact doit laisser la trajectoire identique a la reference.
#
# usage : tests/trajectoire.sh EXE [--maj] [--jeu NOM] [--instances "a b c"] [-- options de jikken...]
#
# Pour chaque instance : EXE 2 <sortie> 100 30 <instance> [options], donc deux essais a la suite dans le meme
# processus (le second essai part de l'etat du generateur laisse par le premier). On garde :
#   - les lignes "generation: meilleur moyenne" (sans le temps eventuel " t=...") ;
#   - les lignes "n = essai val = ... Gen = ..." (sans les temps) ;
#   - les deux meilleurs tours (<sortie>_BestSol), ville par ville ;
# et on compare a tests/references/<jeu>/<instance>.txt. Chaque BestSol passe aussi par valide.py.
# --maj ecrit les references au lieu de comparer. Jeu par defaut : "nagata" (options par defaut, graine 1111).
# Au plus PARA (3 par defaut) processus en parallele (machine partagee). Code de sortie 0 si tout est identique et valide.
set -u
ici="$(cd "$(dirname "$0")" && pwd)"
PY=${PY:-python}
exe="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; shift
maj=0; jeu=nagata; instances="fl1577 pr1002 d1291 u1817 dsj1000 att532"; opts=()
while [ $# -gt 0 ]; do
  case "$1" in
    --maj) maj=1 ;;
    --jeu) jeu=$2; shift ;;
    --instances) instances=$2; shift ;;
    --) shift; opts=("$@"); break ;;
    *) echo "argument inconnu : $1"; exit 2 ;;
  esac
  shift
done
sorties="$ici/sorties/traj_$jeu"; refs="$ici/references/$jeu"
mkdir -p "$sorties" "$refs"

un() {  # instance
  local i=$1 o="$sorties/$1"
  rm -f "$o"_BestSol "$o"_Result
  local t0=$(date +%s.%N)
  "$exe" 2 "$o" 100 30 "$ici/instances/$i.tsp" "${opts[@]}" > "$o.log" 2> "$o.err"
  local c=$?
  local t1=$(date +%s.%N)
  { grep -E '^[0-9]+: ' "$o.log" | sed 's/ t=.*//'
    grep -E '^n = ' "$o.log" | sed 's/ Time = .*//'
    cat "$o"_BestSol 2>/dev/null; } | tr -d '\r' > "$o.txt"   # fins de ligne Windows (\r\n) ignorees
  awk -v i=$i -v c=$c -v a=$t0 -v b=$t1 'BEGIN{printf "%-8s code=%d %.1f s\n", i, c, b-a}' > "$o.duree"
}

for i in $instances; do
  while [ "$(jobs -rp | wc -l)" -ge "${PARA:-3}" ]; do wait -n; done
  un "$i" &
done
wait

echec=0
for i in $instances; do
  o="$sorties/$i"
  res=$(grep '^n = ' "$o.txt" | sed 's/ Gen = .*//' | awk '{printf "%s ", $NF}')
  if ! grep -q 'code=0 ' "$o.duree"; then
    etat="CODE DE SORTIE NON NUL"; echec=1
  elif ! "$PY" "$ici/valide.py" "$ici/instances/$i.tsp" "$o"_BestSol > "$o.valide" 2>&1; then
    etat="TOUR INVALIDE ($(head -1 "$o.valide"))"; echec=1
  elif [ $maj = 1 ]; then
    cp "$o.txt" "$refs/$i.txt"; etat="reference ecrite"
  elif [ ! -f "$refs/$i.txt" ]; then
    etat="PAS DE REFERENCE"; echec=1
  elif tr -d '\r' < "$refs/$i.txt" | cmp -s "$o.txt" -; then
    etat="identique ($(wc -l < "$o.txt") lignes)"
  else
    l=$(tr -d '\r' < "$refs/$i.txt" | cmp "$o.txt" - | sed 's/.*line //')
    etat="DIFFERENT a partir de la ligne $l : '$(sed -n "${l}p" "$o.txt" | cut -c1-60)' au lieu de '$(sed -n "${l}p" "$refs/$i.txt" | tr -d '\r' | cut -c1-60)'"
    echec=1
  fi
  echo "$(cat "$o.duree") val=[ $res] $etat"
done
[ $echec = 0 ] && echo "TRAJECTOIRE ($jeu) : OK" || echo "TRAJECTOIRE ($jeu) : ECHEC"
exit $echec
