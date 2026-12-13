# eax-fork : GA-EAX de Nagata (version Large), modifications une par une

Fork de [GA-EAX](README_GA-EAX.md) (Yuichi Nagata, licence MIT, voir `LICENSE`), version `Large`
(distances calculees a la volee, memoire O(n·k)). Le premier commit est le code d'origine sans
modification ; chaque commit suivant apporte une seule modification, avec dans son message ce qu'elle
fait, pourquoi, et le test passe. Documentation d'origine : `README` (GA_EAX_1.0) et `README_GA-EAX.md`.

## Compilation

```bash
./build.sh                 # jikken.exe, g++ MinGW (/e/install/mingw64/bin/g++), -O3
./build.sh autre.exe       # autre nom de sortie
```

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
| `--max-gen N` | arret de l'essai apres N generations |
| `--time-limit S` | arret de l'essai apres S secondes de temps reel (initialisation comprise) |
| `--write-pop` | population finale de chaque essai dans `<prefixe>_POP_<essai>` |
| `--checkpoint-interval S` | toutes les S secondes : meilleur tour dans `<prefixe>_Checkpoint.tour`, une ligne dans `.log` |
| `--pop-snapshot` | a chaque point de controle, aussi la population dans `<prefixe>_POP_snapshot` (precedente : `.prev`) |
| `--start-stage2` | commencer au Stage II (Block2), pour reprendre une population sauvegardee |

Sans option, le programme suit exactement la trajectoire du code d'origine (voir Tests).

## Tests

Les scripts sont en bash (Git Bash) ; `valide.py` demande Python 3 (variable `PY`, par defaut
`python`). Les sorties vont dans `tests/sorties/` (ignore par git).

### Trajectoire (changements exacts)

```bash
tests/trajectoire.sh jikken.exe            # compare a tests/references/nagata/
tests/trajectoire.sh jikken.exe --maj      # reecrit les references (seulement pour un changement voulu)
PARA=1 tests/trajectoire.sh jikken.exe     # un seul processus a la fois
tests/trajectoire.sh jikken.exe --jeu g7 -- --option   # autre jeu de references, options passees a jikken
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

### Qualite (changements non exacts, et temps)

```bash
tests/qualite.sh jikken.exe ETIQUETTE [--graines "1 2 3"] [--instances "rl11849 usa13509"] [--pop 100] [--max 3] [-- options]
```

Par defaut : rl11849, usa13509, d18512 et pla33810 (CEIL_2D), graines 1 a 3, pop 100, 30 enfants.
Ajoute une ligne par run a `tests/resultats/qualite.csv` (longueur, ecart a l'optimum de
`tests/optima.txt`, generations, temps) et affiche un resume par instance. Au plus 3 runs en parallele.

### Instances

`tests/instances/` : copies d'instances de `D:\NewTSP\tsplib`, normalisees au format `MOT : valeur`
qu'attend le parseur d'origine :

```bash
sed -E 's/^([A-Z_]+)[ \t]*:[ \t]*/\1 : /' /d/NewTSP/tsplib/X.tsp > tests/instances/X.tsp
```
