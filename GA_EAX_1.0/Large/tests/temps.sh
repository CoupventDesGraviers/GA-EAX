#!/bin/bash
# Mesure de temps, executables l'un apres l'autre (un seul processus a la fois), meme graine.
#
# usage : tests/temps.sh [--instance rl11849] [--gen 300] [--pop 100] [--tours 1] EXE1 [EXE2 ...] [-- options]
#
# Pour chaque executable : EXE 1 <sortie> POP 30 <instance> --max-gen GEN [options]. Affiche :
#   lecture = temps reel total - temps de l'essai (lecture de l'instance et voisins, Define),
#   init    = t de la generation 0 (InitPop : 2-opt des tours aleatoires),
#   eax     = t(derniere generation) - t(0) (GEN generations d'EAX, moins si l'essai finit avant),
# et si les trajectoires ("generation: meilleur moyenne") sont identiques a celle du premier executable.
# --tours K : K passages alternes (EXE1 EXE2 ... EXE1 EXE2 ...), pour juger du bruit (machine partagee).
set -u
ici="$(cd "$(dirname "$0")" && pwd)"
inst=rl11849; gen=300; pop=100; tours=1; exes=(); opts=()
while [ $# -gt 0 ]; do
  case "$1" in
    --instance) inst=$2; shift ;;
    --gen) gen=$2; shift ;;
    --pop) pop=$2; shift ;;
    --tours) tours=$2; shift ;;
    --) shift; opts=("$@"); break ;;
    *) exes+=("$(cd "$(dirname "$1")" && pwd)/$(basename "$1")") ;;
  esac
  shift
done
[ ${#exes[@]} = 0 ] && { echo "usage : tests/temps.sh [options] EXE1 [EXE2 ...] [-- options]"; exit 2; }
d="$ici/sorties/temps"; mkdir -p "$d"
for ((k = 1; k <= tours; ++k)); do
  for ((x = 0; x < ${#exes[@]}; ++x)); do
    e=${exes[$x]}; n=$(basename "$e" .exe); o="$d/${x}_${n}_$inst"   # numero : deux exe peuvent avoir le meme nom
    rm -f "$o"_BestSol "$o"_Result
    t0=$(date +%s.%N)
    "$e" 1 "$o" $pop 30 "$ici/instances/$inst.tsp" --max-gen $gen "${opts[@]}" > "$o.log" 2> "$o.err"
    c=$?; t1=$(date +%s.%N)
    grep -E '^[0-9]+: ' "$o.log" | sed 's/ t=.*//' > "$o.traj"
    a=$(grep -E '^0: ' "$o.log" | sed 's/.* t=//'); b=$(grep -E '^[0-9]+: ' "$o.log" | tail -1 | sed 's/.* t=//')
    ref="$d/0_$(basename "${exes[0]}" .exe)_$inst.traj"
    same="trajectoire identique"; cmp -s "$o.traj" "$ref" || same="TRAJECTOIRE DIFFERENTE"
    [ $c = 0 ] || same="CODE DE SORTIE $c"
    awk -v n=$n -v T=$(awk -v a=$t0 -v b=$t1 'BEGIN{print b-a}') -v a=$a -v b=$b -v s="$same" -v v="$(tail -1 "$o.traj" | cut -d' ' -f2)" \
      'BEGIN{ printf "%-22s lecture %6.1f s  init %6.1f s  eax %6.1f s  meilleur %s  %s\n", n, T-b, a, b-a, v, s }'
  done
done
