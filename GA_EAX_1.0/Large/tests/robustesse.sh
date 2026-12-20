#!/bin/bash
# Programme complet (main compris), la ou les tests unitaires ne voient qu'une partie des fichiers :
#   - memoire gardee (tests/memoire/gardes.cpp, Windows) : aucun acces hors d'un bloc, sur plusieurs jeux d'options ;
#   - un resultat qui ne peut pas etre ecrit donne un code de sortie non nul ;
#   - plusieurs essais : la population initiale n'est jamais un fichier que le run ecrase.
# usage : tests/robustesse.sh       Au plus PARA (3) processus en parallele.
set -u
ici="$(cd "$(dirname "$0")" && pwd)"; src="$ici/.."; inst="$ici/instances"
d="$ici/sorties/robustesse"; rm -rf "$d"; mkdir -p "$d"
echec=0
verifie() { if [ "$2" = "$3" ]; then echo "$1 : OK"; else echo "$1 : ECHEC (code $2 au lieu de $3)"; echec=1; fi; }

"$src/build.sh" "$d/prog.exe" || exit 2
if "$src/build.sh" "$d/gardes.exe" -O1 -g -fno-tree-vectorize -D_GLIBCXX_ASSERTIONS "$ici/memoire/gardes.cpp" 2> "$d/gardes.cerr"; then
  awk 'BEGIN{ srand(3); print "NAME : petit\nDIMENSION : 30\nEDGE_WEIGHT_TYPE : EUC_2D\nNODE_COORD_SECTION"
              for(i=1;i<=30;i++) print i, int(rand()*100), int(rand()*100) }' > "$d/n30.tsp"
  GARDE=temoin "$d/gardes.exe" > /dev/null 2>&1; verifie "garde : acces hors bloc volontaire detecte" $? 77
  cas() { local g=$1 n=$2; shift 2; GARDE=$g "$d/gardes.exe" "$1" "$d/${g}_$n" "${@:2}" > "$d/${g}_$n.log" 2>&1; echo $? > "$d/${g}_$n.code"; }
  noms="n30 kroA100 pr1002 att532 d1291"
  for g in fin debut; do for n in $noms; do
    while [ "$(jobs -rp | wc -l)" -ge "${PARA:-3}" ]; do wait -n; done
    case $n in
      n30) cas $g $n 2 30 30 "$d/n30.tsp" & ;;
      kroA100) cas $g $n 2 30 30 "$inst/$n.tsp" & ;;
      pr1002) cas $g $n 1 30 30 "$inst/$n.tsp" --write-pop --checkpoint-interval 1 --pop-snapshot & ;;
      att532) cas $g $n 1 30 30 "$inst/$n.tsp" --g7-min 5 --hilbert --2opt-rapide & ;;
      d1291) cas $g $n 1 20 10 "$inst/$n.tsp" --start-stage2 --max-gen 8 & ;;
    esac
  done; done
  wait
  for g in fin debut; do for n in $noms; do verifie "memoire gardee ($g) $n" "$(cat "$d/${g}_$n.code")" 0; done; done
else
  echo "memoire gardee : non testee (Windows seulement, voir $d/gardes.cerr)"
fi

k="$inst/kroA100.tsp"
run() { "$d/prog.exe" "$@" > "$d/run.log" 2>&1; }
for s in _Result _BestSol _POP_0.tmp; do
  mkdir "$d/ko$s"; run 1 "$d/ko" 30 30 "$k" --write-pop; verifie "ecriture de $s impossible" $? 1; rm -rf "$d"/ko*
done
echo garde > "$d/p_essai0.tmp"; run 1 "$d/p" 30 30 "$k" --max-gen 3 --write-pop; verifie "population ecrite" $? 0
[ "$(cat "$d/p_essai0.tmp" 2>/dev/null)" = garde ]; verifie "fichier <prefixe>_essai0.tmp existant intact" $? 0
{ echo "100 -1"; seq 1 99 | tr '\n' ' '; echo 1; } > "$d/double.txt"
run 1 "$d/q" 1 30 "$k" "$d/double.txt"; verifie "population initiale : ville en double et longueur -1 refusees" $? 1
cp "$d/p_POP_0" "$d/p_POP_snapshot"; cp "$d/p_POP_0" "$d/copie"
run 2 "$d/p" 30 30 "$k" "$d/p_POP_0" --write-pop; verifie "2 essais, population initiale = _POP_0" $? 2
cp "$d/copie" "$d/p_POP_0.tmp"; run 2 "$d/p" 30 30 "$k" "$d/p_POP_0.tmp" --write-pop; verifie "2 essais, population initiale = _POP_0.tmp" $? 2
rm -f "$d/p_POP_0.tmp"
run 2 "$d/p" 30 30 "$k" "$d/p_POP_snapshot" --checkpoint-interval 1 --pop-snapshot; verifie "2 essais, population initiale = _POP_snapshot" $? 2
run 1 "$d/p" 30 30 "$k" "$d/p_POP_snapshot" --checkpoint-interval 1 --pop-snapshot; verifie "1 essai, reprise de _POP_snapshot" $? 0
run 2 "$d/p" 30 30 "$k" "$d/copie" --write-pop; verifie "2 essais, population initiale a part" $? 0
[ "$(grep '^0: ' "$d/run.log" | sed 's/ t=.*//' | sort -u | wc -l)" = 1 ]; verifie "2 essais partis de la meme population" $? 0

# --g7 demande plus de 100 villes ; un graphe au nombre d'aretes negatif est refuse
villes() { awk -v n=$1 'BEGIN{ srand(2); print "DIMENSION : " n "\nEDGE_WEIGHT_TYPE : EUC_2D\nNODE_COORD_SECTION"
                                for(i=1;i<=n;i++) print i, int(rand()*1000), int(rand()*1000) }' > "$d/n$1.tsp"; }
villes 101
run 1 "$d/g" 10 10 "$k" --g7; verifie "--g7, 100 villes : refuse" $? 1
run 1 "$d/g" 10 10 "$d/n101.tsp" --g7; verifie "--g7, 101 villes" $? 0
echo "101 -5" > "$d/neg.txt"; run 1 "$d/g" 10 10 "$d/n101.tsp" --graph "$d/neg.txt"; verifie "--graph, nombre d'aretes negatif : refuse" $? 1

[ $echec = 0 ] && echo "ROBUSTESSE : OK" || echo "ROBUSTESSE : ECHEC"
exit $echec
