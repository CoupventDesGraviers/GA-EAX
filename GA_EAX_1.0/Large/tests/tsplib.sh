#!/bin/bash
# Non-regression sur TSPLIB : trajectoire complete d'un executable comparee a celle d'une reference.
#
# usage : tests/tsplib.sh --ref EXE_REF [--ref-autres EXE] EXE [--min-n N] [--max-n N] [--instances "a b"]
#                         [--pop 100] [--enfants 30] [--refaire] [-- options de EXE]
#
# Instances : celles de TSPLIB (dossier donne par la variable TSPLIB) de type EUC_2D, CEIL_2D ou ATT,
# de --min-n (1) a --max-n (40000) villes, ou la liste --instances. Copies normalisees au format "MOT : valeur"
# (seul lu par le code d'origine) dans tests/sorties/tsplib/inst/.
# EXE_REF sert pour EUC_2D ; --ref-autres (par defaut EXE_REF) pour CEIL_2D et ATT, que le code d'origine
# calcule faux. Chaque run : X 1 <sortie> POP ENFANTS <instance> (graine fixe 1111), un essai complet.
# On compare les lignes "generation: meilleur moyenne", la ligne de resultat (sans les temps) et le meilleur
# tour ville par ville ; chaque tour passe par valide.py ; ecart a l'optimum de TSPLIB/solutions.
# Les sorties sont gardees dans tests/sorties/tsplib/<nom de l'exe>_p<pop>[_e<enfants>][_o<options>]/ :
# un run deja fait n'est pas relance, sauf si l'executable est plus recent que lui (--refaire pour tout
# relancer). Au plus PARA (3) processus en parallele, les plus grandes d'abord.
set -u
ici="$(cd "$(dirname "$0")" && pwd)"
PY=${PY:-python}
TSPLIB=${TSPLIB:?dossier des fichiers .tsp et du fichier solutions de TSPLIB}
abs() { echo "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; }
ref=; refa=; exe=; minn=1; maxn=40000; liste=; pop=100; enf=30; refaire=0; opts=()
while [ $# -gt 0 ]; do
  case "$1" in
    --ref) ref=$(abs "$2"); shift ;;
    --ref-autres) refa=$(abs "$2"); shift ;;
    --min-n) minn=$2; shift ;;
    --max-n) maxn=$2; shift ;;
    --instances) liste=$2; shift ;;
    --pop) pop=$2; shift ;;
    --enfants) enf=$2; shift ;;
    --refaire) refaire=1 ;;
    --) shift; opts=("$@"); break ;;
    -*) echo "argument inconnu : $1"; exit 2 ;;
    *) exe=$(abs "$1") ;;
  esac
  shift
done
[ -z "$ref" ] || [ -z "$exe" ] && { echo "usage : tests/tsplib.sh --ref EXE_REF [--ref-autres EXE] EXE ..."; exit 2; }
[ -z "$refa" ] && refa=$ref
base="$ici/sorties/tsplib"; inst="$base/inst"; mkdir -p "$inst"
nom() {
  local b=$(basename "$1" .exe)_p$pop
  [ "$enf" != 30 ] && b=${b}_e$enf
  [ "$1" = "$exe" ] && [ ${#opts[@]} -gt 0 ] && b=${b}_o$(echo "${opts[*]}" | cksum | cut -d' ' -f1)
  echo "$b"
}
for x in "$ref" "$refa"; do
  [ "$(nom "$x")" = "$(nom "$exe")" ] && { echo "reference et executable teste ont le meme nom ($(nom "$exe")) : sorties confondues, renommer l'un des deux"; exit 2; }
done
[ "$ref" != "$refa" ] && [ "$(nom "$ref")" = "$(nom "$refa")" ] && { echo "les deux references ont le meme nom ($(nom "$ref")) : renommer l'une des deux"; exit 2; }

# Liste des instances : "n type nom", triee par taille decroissante.
champ() { grep -m1 -E "^$1" "$2" | sed -E 's/^[^:]*:[ \t]*//' | tr -d '\r '; }
table=$(for f in "$TSPLIB"/*.tsp; do
  i=$(basename "$f" .tsp)
  if [ -n "$liste" ]; then case " $liste " in *" $i "*) ;; *) continue ;; esac; fi
  t=$(champ EDGE_WEIGHT_TYPE "$f"); n=$(champ DIMENSION "$f")
  case "$t" in EUC_2D|CEIL_2D|ATT) ;; *) continue ;; esac
  [ "$n" -lt "$minn" ] || [ "$n" -gt "$maxn" ] && continue
  [ -f "$inst/$i.tsp" ] || sed -E 's/^([A-Z_]+)[ \t]*:[ \t]*/\1 : /' "$f" | tr -d '\r' > "$inst/$i.tsp"
  echo "$n $t $i"
done | sort -k1,1nr)

un() {  # exe instance
  local x=$1 i=$2 d="$base/$(nom "$1")"; local o="$d/$i"
  mkdir -p "$d"
  [ $refaire = 0 ] && [ -f "$o.txt" ] && [ -f "$o.duree" ] && [ ! "$x" -nt "$o.duree" ] && return
  rm -f "$o"_BestSol "$o"_Result
  local o2=(); [ "$x" = "$exe" ] && o2=("${opts[@]}")
  local t0=$(date +%s.%N)
  "$x" 1 "$o" $pop $enf "$inst/$i.tsp" "${o2[@]}" > "$o.log" 2> "$o.err"
  local c=$? t1=$(date +%s.%N)
  { grep -E '^[0-9]+: ' "$o.log" | sed 's/ t=.*//'
    grep -E '^n = ' "$o.log" | sed 's/ Time = .*//'
    cat "$o"_BestSol 2>/dev/null; } | tr -d '\r' > "$o.txt"   # fins de ligne Windows (\r\n) ignorees
  awk -v c=$c -v a=$t0 -v b=$t1 'BEGIN{printf "code=%d %.0f\n", c, b-a}' > "$o.duree"
}

while read -r n t i; do
  [ -z "$i" ] && continue
  r=$ref; [ "$t" != EUC_2D ] && r=$refa
  for x in "$r" "$exe"; do
    while [ "$(jobs -rp | wc -l)" -ge "${PARA:-3}" ]; do wait -n; done
    un "$x" "$i" &
  done
done <<< "$table"
wait

echo "ref EUC_2D : $(nom "$ref")   ref CEIL_2D/ATT : $(nom "$refa")   teste : $(nom "$exe") ${opts[*]:-}"
printf "%-12s %7s %-7s %8s %8s %10s %8s  %s\n" instance n type t_ref_s t_exe_s longueur ecart_% etat
echec=0; nid=0; ntot=0
while read -r n t i; do
  [ -z "$i" ] && continue
  r=$ref; [ "$t" != EUC_2D ] && r=$refa
  a="$base/$(nom "$r")/$i"; b="$base/$(nom "$exe")/$i"
  ntot=$((ntot+1))
  len=$(grep '^n = ' "$b.txt" | sed -E 's/.*val = ([0-9]+).*/\1/')
  opt=$(awk -v i=$i '$1==i{print $3}' "$TSPLIB/solutions")
  gap=$(awk -v l=${len:-0} -v o=${opt:-0} 'BEGIN{ if (l==0||o==0) print "NA"; else printf "%.4f", 100*(l-o)/o }')
  if [ "$(cut -d' ' -f1 "$b.duree")" != code=0 ]; then etat="EXE $(cut -d' ' -f1 "$b.duree")"; echec=1
  elif ! "$PY" "$ici/valide.py" "$inst/$i.tsp" "$b"_BestSol > "$b.valide" 2>&1; then etat="TOUR INVALIDE"; echec=1
  elif [ "$(cut -d' ' -f1 "$a.duree")" != code=0 ]; then etat="REF $(cut -d' ' -f1 "$a.duree")"
  elif cmp -s "$a.txt" "$b.txt"; then etat="identique ($(wc -l < "$b.txt") lignes)"; nid=$((nid+1))
  else l=$(cmp "$a.txt" "$b.txt" | sed 's/.*line //'); etat="DIFFERENT a la ligne $l"; echec=1; fi
  printf "%-12s %7s %-7s %8s %8s %10s %8s  %s\n" $i $n $t "$(cut -d' ' -f2 "$a.duree")" "$(cut -d' ' -f2 "$b.duree")" "${len:-NA}" $gap "$etat"
done <<< "$(echo "$table" | sort -k1,1n)"
echo "identiques : $nid / $ntot"
[ $ntot = 0 ] && { echo "aucune instance"; echec=1; }
[ $echec = 0 ] && echo "TSPLIB : OK" || echo "TSPLIB : ECHEC"
exit $echec
