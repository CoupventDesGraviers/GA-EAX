# eax-fork : GA-EAX de Nagata (version Large), modifications une par une

[English version](README.en.md)

Fork de [nagata-yuichi/GA-EAX](https://github.com/nagata-yuichi/GA-EAX) (Yuichi Nagata, licence MIT, voir
[`LICENSE`](../../LICENSE)), version `Large` (distances calculees a la volee, memoire O(n·k)). L'historique part
des commits de Nagata ; chaque commit suivant apporte une seule modification, avec dans son message ce qu'elle
fait, pourquoi, et le test passe. Documentation d'origine : [`README`](../README).

**Pas de version `Normal` ici.** Le `README` d'origine decrit deux versions et conseille `Normal`, plus rapide a
l'epoque. Ce fork ne garde que `Large`, qui a ete accelere : `Normal` est maintenant probablement le plus lent des
deux, sauf peut-etre sur quelques petites instances, ou l'ecart doit rester faible en valeur absolue. Duree totale
mesuree sur une machine (population 100, 30 enfants) : pr1002, 3,5 s avec `Normal` et 3,0 s avec `Large` ; fnl4461,
environ 50 s et 30 s. Si besoin, `Normal` est dans le [depot de Yuichi Nagata](https://github.com/nagata-yuichi/GA-EAX/tree/main/GA_EAX_1.0/Normal).

**Branche `sans-g7`** : la branche `main` sans les options `--g7`, `--g7-min` et `--graph` (graphe des 7
plus proches voisins mutuels). G7 n'a ete regle que sur les instances TSP Art (Mona Lisa) et regresse sur
TSPLIB (rl11849 +0,6 a 1,1 %, usa13509 +0,1 a 0,3 %) : cette branche est la version a utiliser partout ou
les 7 plus proches voisins ne suffisent pas. Elle garde le mode exact (sans option : trajectoire de Nagata),
`--2opt-rapide`, `--rand30` et `--hilbert`, et recoit les memes corrections que `main`.

## Licence

Le code d'origine de Yuichi Nagata et les modifications de ce fork sont sous licence MIT (voir
[`LICENSE`](../../LICENSE)). Les instances TSPLIB ne sont pas couvertes (voir [Instances](#instances)).

## Utilisation de l'IA

**Toutes les modifications de ce fork (code, tests, scripts de mesure, documentation, commits et messages de
commit) ont ete ecrites par une IA, Claude (Anthropic), avec Claude Code.** Le guidage des travaux est de
Coupvent des Graviers : objectifs, methode, contraintes et decisions. Chaque commit du fork porte la mention
`Co-Authored-By: Claude`.

Le code d'origine de Yuichi Nagata est anterieur a ces travaux et n'est pas concerne ; Yuichi Nagata ne
participe pas a ce fork. Comme le code d'origine, il est fourni sans garantie (voir `LICENSE`) : verifiez les
resultats avant de vous y fier.

## Compilation

```bash
./build.sh                 # jikken.exe, g++ du PATH (ou variable CXX), -O3
./build.sh autre.exe       # autre nom de sortie
```

Il faut un compilateur C++17. Developpe et teste sous Windows avec g++ 14.2 (MinGW-w64) et Git Bash. Le mode exact
reproduit le code d'origine compile sous Windows : le generateur `rand()` de Windows est ecrit dans `rand.h`, la suite
est donc la meme sous un autre systeme (non teste).

## Utilisation

```
jikken.exe <essais> <prefixe> <N_pop> <N_ch> <instance.tsp> [population initiale]
```

Sorties : `<prefixe>_Result` (une ligne par essai), `<prefixe>_BestSol` (meilleur tour de chaque essai),
sur la sortie standard une ligne `generation: meilleur moyenne t=<secondes>` par generation.

Options (apres les cinq arguments ; un argument qui n'est pas une option est la population initiale) :

| option | effet |
|---|---|
| `--seed N` | graine (1111 par defaut, celle du code d'origine) |
| `--max-gen N` | arret de l'essai apres N generations (0 : pas de limite) |
| `--time-limit S` | arret de l'essai apres S secondes de temps reel (initialisation comprise ; 0 : pas de limite) |
| `--write-pop` | population finale de chaque essai dans `<prefixe>_POP_<essai>` |
| `--checkpoint-interval S` | toutes les S secondes : meilleur tour dans `<prefixe>_Checkpoint.tour`, une ligne dans `.log` |
| `--pop-snapshot` | a chaque point de controle, aussi la population dans `<prefixe>_POP_snapshot` (precedente : `.prev`) |
| `--start-stage2` | commencer au Stage II (Block2), pour reprendre une population sauvegardee |

Options non exactes (autre trajectoire que le code d'origine ; aucune n'est active par defaut) :

| option | effet |
|---|---|
| `--2opt-rapide` | 2-opt de la population initiale sans la chasse des villes actives (O(N^2) chez Nagata) |
| `--rand30` | tirages `Rand() % n` sur 30 bits quand n > 32768 (identique a Nagata en dessous) |
| `--hilbert` | villes renumerotees selon une courbe de Hilbert (localite memoire) ; fichiers en numerotation d'origine ; implique `--rand30` |

Sans option, le programme suit exactement la trajectoire du code d'origine (voir Tests). Seule exception, a partir de
137 enfants par generation : la regle d'arret d'origine pouvait ne jamais se declencher (run sans fin), elle est corrigee. Les mesures de
chaque option sont dans les messages de commit et dans `tests/resultats/qualite.csv`.

## Tests

Les scripts sont en bash (Git Bash) ; `valide.py` demande Python 3 (variable `PY`, par defaut
`python`). Les sorties vont dans `tests/sorties/` (ignore par git).

### Trajectoire (changements exacts)

```bash
tests/trajectoire.sh jikken.exe            # compare a tests/references/nagata/
tests/trajectoire.sh jikken.exe --maj      # reecrit les references (seulement pour un changement voulu)
PARA=1 tests/trajectoire.sh jikken.exe     # un seul processus a la fois
tests/trajectoire.sh jikken.exe --jeu autre -- --option   # autre jeu de references, options passees a jikken
```

Sur fl1577, pr1002, d1291, u1817 (EUC_2D), dsj1000 (CEIL_2D) et att532 (ATT) : deux essais complets,
pop 100, 30 enfants, graine fixe.
Les lignes `generation: meilleur moyenne`, les resultats des essais et les deux meilleurs tours (ville
par ville) doivent etre identiques a la reference, ecrite avec le code d'origine compile (commit
« Compilation MinGW ») ; celles de dsj1000 et att532 avec le commit qui ajoute CEIL_2D et ATT, le
code d'origine ne lisant que EUC_2D. Chaque meilleur tour passe aussi le test de validite. Environ 40 s.

### Validite

```bash
python tests/valide.py tests/instances/d1291.tsp sortie_BestSol [autres fichiers de tours]
```

Pour chaque tour : permutation de 1..N, et longueur recalculee en Python, independamment du programme
(EUC_2D, CEIL_2D, ATT), egale a la longueur annoncee.

### Memoire non initialisee

```bash
PARA=1 tests/memoire.sh [--motifs "0x01 0xFF 0x5A"] [--instances "att532 d1291 fl1577"]
```

Recompile le programme avec `tests/memoire/remplir.cpp`, qui remplit toute memoire allouee par `new`
d'un motif d'octets, puis lance le test de trajectoire pour chaque motif. Une trajectoire qui change avec
le motif lit de la memoire non initialisee (c'est ainsi qu'ont ete trouves `fBest_Num_E` et la colonne
100 de `fEdgeFreq`).

### Programme complet

```bash
tests/robustesse.sh
```

Lance le programme entier avec une page memoire interdite juste apres, puis juste avant chaque bloc de `new` (Windows) :
tout acces hors d'un tableau l'arrete. Verifie aussi le code de sortie quand un resultat ne peut pas etre ecrit, et le
refus, avec plusieurs essais, d'une population initiale que le run ecraserait.

### Tests unitaires

```bash
tests/unitaires/lancer.sh
```

Compile chaque `tests/unitaires/*.cpp` avec les sources du fork et le lance sur les petites instances de
`tests/instances/` :
- `parents_identiques` : croisement de deux parents identiques (aucun cycle AB) ;
- `croisement_petits` : croisements aleatoires sur 5 a 160 villes, avec gardes memoire : tour, longueur, rangs et
  frequences de l'enfant exacts, aucune ecriture hors des tableaux ;
- `voisins` : listes de voisins par la grille identiques a la boucle d'origine (villes, ordre, distances) ;
- `segments_2opt` : echanges du 2-opt sur 2 a 400 villes, compares a un renversement fait sur un simple tableau ;
- `evaluateur` : tours ecrits puis relus, tours invalides refuses, longueurs au-dela de 2^30, instances aplaties ;
- `sauvegardes` : population relue, sauvegarde precedente intacte si l'ecriture echoue, dossier de sortie absent ;
- `rand_ucrt` : `Rand()` en ligne identique a `rand()` de Windows (4 graines x 1e7 tirages) ;
- `deux_opt` : tours valides, part d'optimums locaux et longueur moyenne du 2-opt initial, `Sub()` de
  Nagata et `--2opt-rapide`.

### Temps

```bash
tests/temps.sh [--instance rl11849] [--gen 300] [--pop 100] [--tours 1] EXE1 [EXE2 ...] [-- options]
```

Lance les executables l'un apres l'autre (meme charge) et donne pour chacun la lecture de l'instance,
l'initialisation (2-opt de la population, temps de la generation 0) et la partie EAX (generations 0 a G),
et si la trajectoire est identique a celle du premier. Les options sont passees a tous.

### Non-regression sur TSPLIB

```bash
TSPLIB=/chemin/tsplib tests/tsplib.sh --ref bins/c01_origine.exe --ref-autres bins/t/2da2334.exe jikken.exe [--max-n 40000] [--instances "a b"]
```

Toutes les instances EUC_2D, CEIL_2D et ATT du dossier `$TSPLIB` (fichiers `.tsp` et fichier `solutions`) jusqu'a `--max-n` villes :
un essai complet, pop 100, 30 enfants, graine 1111, pour la reference et pour l'executable teste ; trajectoire
complete comparee (lignes de generation, resultat, meilleur tour), tour valide, ecart a l'optimum. La reference
EUC_2D est le code d'origine compile (`fab2295`) ; CEIL_2D et ATT, que le code d'origine calcule faux, se comparent a un
autre executable (`--ref-autres`). Les runs deja faits sont gardes dans `tests/sorties/tsplib/` et ne sont pas
relances, sauf si l'executable est plus recent. Jusqu'a 33810 villes : 6445 s de runs pour la reference, 4077 s pour main, soit environ 1 h avec 3 processus.

### Qualite (changements non exacts, et temps)

```bash
tests/qualite.sh jikken.exe ETIQUETTE [--graines "1 2 3"] [--instances "rl11849 usa13509"] [--pop 100] [--max 3] [-- options]
```

Par defaut : rl11849, usa13509, d18512 et pla33810 (CEIL_2D), graines 1 a 3, pop 100, 30 enfants.
Ajoute une ligne par run a `tests/resultats/qualite.csv` (longueur, ecart a l'optimum de
`tests/optima.txt`, generations, temps) et affiche un resume par instance. Au plus 3 runs en parallele.

### Instances

Les instances TSPLIB sont des donnees de tiers, **non couvertes par la licence MIT du depot** : provenance et
conditions dans [`tests/instances/README.md`](tests/instances/README.md).

`tests/instances/` : copies d'instances de TSPLIB, normalisees au format `MOT : valeur`
qu'attend le parseur d'origine :

```bash
sed -E 's/^([A-Z_]+)[ \t]*:[ \t]*/\1 : /' $TSPLIB/X.tsp > tests/instances/X.tsp
```
