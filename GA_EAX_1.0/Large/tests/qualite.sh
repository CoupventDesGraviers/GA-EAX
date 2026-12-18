#!/bin/bash
# Script de qualite : plusieurs graines sur de grandes instances TSPLIB, ecart a l'optimum connu et temps.
#
# usage : tests/qualite.sh EXE ETIQUETTE [--graines "1 2 3"] [--instances "..."] [--pop 100] [--enfants 30]
#                          [--max 3] [-- options de jikken...]
#
# Instances par defaut : rl11849 usa13509 d18512 pla33810 (CEIL_2D). Une graine "-" lance le programme sans
# --seed (graine fixe 1111 du code d'origine, seule possibilite avant l'option --seed).
# Chaque run : EXE 1 <sortie> POP ENFANTS <instance> [--seed g] [options], au plus --max (3) en parallele.
# Chaque meilleur tour est verifie par valide.py. Une ligne par run est ajoutee a tests/resultats/qualite.csv :
#   etiquette;instance;graine;longueur;optimum;ecart_%;generations;t_init_s;t_total_s;valide;options
# puis un resume par instance est affiche, sur toutes les lignes de cette etiquette (runs precedents compris).
# Code de sortie 1 si un run de cette etiquette a echoue.
set -u
ici="$(cd "$(dirname "$0")" && pwd)"
PY=${PY:-python}
exe="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; etiq=$2; shift 2
graines="1 2 3"; instances="rl11849 usa13509 d18512 pla33810"; pop=100; enfants=30; max=3; opts=()
while [ $# -gt 0 ]; do
  case "$1" in
    --graines) graines=$2; shift ;;
    --instances) instances=$2; shift ;;
    --pop) pop=$2; shift ;;
    --enfants) enfants=$2; shift ;;
    --max) max=$2; shift ;;
    --) shift; opts=("$@"); break ;;
    *) echo "argument inconnu : $1"; exit 2 ;;
  esac
  shift
done
sorties="$ici/sorties/qualite/$etiq"; mkdir -p "$sorties"
csv="$ici/resultats/qualite.csv"
[ -f "$csv" ] || echo "etiquette;instance;graine;longueur;optimum;ecart_%;generations;t_init_s;t_total_s;valide;options" > "$csv"

un() {  # instance graine
  local i=$1 g=$2 o="$sorties/${1}_s$2"
  local sg=(); [ "$g" != "-" ] && sg=(--seed "$g")
  rm -f "$o"_BestSol "$o"_Result
  local t0=$(date +%s.%N)
  "$exe" 1 "$o" $pop $enfants "$ici/instances/$i.tsp" "${sg[@]}" "${opts[@]}" > "$o.log" 2> "$o.err"
  local c=$? t1=$(date +%s.%N)
  local opt=$(awk -v i=$i '$1==i{print $2}' "$ici/optima.txt")
  local r=($(tail -1 "$o"_Result 2>/dev/null))   # essai longueur generations t_init t_total
  local v="non"; "$PY" "$ici/valide.py" "$ici/instances/$i.tsp" "$o"_BestSol > "$o.valide" 2>&1 && v="oui"
  [ $c != 0 ] && v="code=$c"
  local len=${r[1]:-NA}
  local gap=$(awk -v l=$len -v o=$opt 'BEGIN{ if (l=="NA" || o=="") print "NA"; else printf "%.4f", 100*(l-o)/o }')
  echo "$etiq;$i;$g;$len;$opt;$gap;${r[2]:-NA};${r[3]:-NA};$(awk -v a=$t0 -v b=$t1 'BEGIN{printf "%.0f", b-a}');$v;${opts[*]:-}" >> "$csv"
}

for i in $instances; do
  for g in $graines; do
    while [ "$(jobs -rp | wc -l)" -ge "$max" ]; do wait -n; done
    un "$i" "$g" &
  done
done
wait

echo "== $etiq (pop $pop, $enfants enfants, graines : $graines, options : ${opts[*]:-aucune})"
awk -F';' -v e="$etiq" '$1==e{ n[$2]++; t[$2]+=$9; if($6!="NA"){ k[$2]++; s[$2]+=$6; if(!($2 in m)||$6+0<m[$2])m[$2]=$6+0 }; if($10!="oui"){bad[$2]++; echec=1}; liste[$2]=liste[$2]" "$4 }
  END{ for(i in n) printf "%-9s ecart moyen %s %% (min %s), temps moyen %.0f s, longueurs :%s%s\n", i, (k[i]? sprintf("%.4f",s[i]/k[i]) : "NA"), (k[i]? sprintf("%.4f",m[i]) : "NA"), t[i]/n[i], liste[i], (bad[i]? "  INVALIDES : " bad[i] : "") | "sort"
       close("sort"); exit echec }' "$csv"
