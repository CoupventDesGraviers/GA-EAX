# Bilan par commit (14/12/2026)

Machine : 4 coeurs, partagee (autres calculs et 3 processus de test au plus) : les temps varient de
+-5 % d'une mesure a l'autre. Sources des chiffres : `tests/resultats/qualite.csv` et `tests/temps.sh`
(sorties brutes non versionnees).

## Changements exacts : temps (trajectoire identique a Nagata a chaque commit)

Chaque commit recompile dans un worktree, `tests/temps.sh` sur rl11849, pop 100, 30 enfants, un passage
chacun, l'un apres l'autre. Stage I : 300 generations depuis zero. Stage II : 30 generations depuis
`--start-stage2` (Block2 sur la population initiale). Meilleur a la fin : 952718 (Stage I) et 975472
(Stage II) pour tous.

| commit | changement | lecture | init (2-opt) | EAX Stage I | EAX Stage II |
|---|---|---|---|---|---|
| 2da2334 | apres corrections (a) et interface (b) | 9,4 s | 21,2 s | 46,3 s | 43,1 s |
| 347fb59 | 2-opt : distance invariante sortie de la boucle | 9,2 | 20,5 | 47,1 | 42,9 |
| d27bf8d | tBest recopie seulement quand il est lu | 9,3 | 20,6 | 47,9 | 44,5 |
| 76dab09 | recollage : distances sorties des boucles | 9,2 | 20,6 | 47,8 | 42,2 |
| f0b69eb | recollage : borne avant Direct( b, d ) | 9,3 | 22,1 | 54,0 | 37,9 |
| b215569 | voisins et distances en un bloc | 10,4 | 21,7 | 52,3 | 36,5 |
| b356ffc | TIndi en un bloc | 10,4 | 21,7 | 38,3 | 30,8 |
| 23c2ee3 | autres matrices contigues | 10,6 | 16,2 | 34,8 | 32,0 |
| d07d33b | voisins par une grille | 0,3 | 16,2 | 35,6 | 32,8 |
| 7c0d0da | Rand() en ligne | 0,3 | 16,3 | 33,7 | 30,8 |
| c862d42 | Add_AB / Delete_AB par lignes | 0,3 | 16,0 | 33,8 | 29,1 |
| 3558db2 | remise a zero partielle de fWeight_RR | 0,3 | 16,0 | 33,9 | 28,9 |
| 25953cb | tris en O(n log n) | 0,3 | 16,2 | 31,7 | 26,4 |
| 69df25c | listes inverses du 2-opt a plat | 0,3 | 15,7 | 33,2 | 25,9 |

Total (lecture + init + EAX) : Stage I 76,9 s -> 49,2 s (-36 %), Stage II 77,3 s -> 41,4 s (-46 %).
Les ecarts de quelques secondes entre lignes voisines sont dans le bruit (par exemple f0b69eb au Stage I) ;
les mesures appariees de chaque message de commit sont plus fiables pour un commit isole.

## Non-regression des changements a, b et c sur TSPLIB (14/12/2026)

`tests/tsplib.sh` : 83 instances TSPLIB (toutes les EUC_2D, CEIL_2D et ATT de 48 a 33810 villes), un essai
complet chacune, pop 100, 30 enfants, graine 1111. Reference : le code d'origine compile (c01_origine) pour EUC_2D,
2da2334 (fin des corrections et de l'interface) pour CEIL_2D et ATT. Teste : master (5dbb3c2), sans option.

- **82 / 83 trajectoires identiques** a la reference (generations, resultat, meilleur tour ville par ville),
  tous les tours valides, de att48 a pla33810.
- **kroB200** : le code d'origine plante une fois sur deux (« Assertion failed: Arg[0] > -999999999 », sort.cpp,
  ou code 127), de facon non deterministe : il lit de la memoire non initialisee ou corrompue (fBest_Num_E,
  colonne 100 de fEdgeFreq, debordement de fSegPosiList). Un run qui va au bout (verifie sur un) donne 120 lignes identiques a
  celles de master. Le fork ne plante pas.
- **Bug trouve** : debordement de fSegPosiList dans BackToPa1 / GoToBest (code de Nagata), visible a la sortie
  sur eil51, berlin52, pr76, pr107 (code 127, tas corrompu). Corrige en 5dbb3c2, trajectoire inchangee.
- Temps (somme des runs) : 6445 s pour la reference, 4077 s pour master (-37 %) ; sur les grandes instances :
  rl11849 303 -> 181 s, usa13509 687 -> 404 s, brd14051 761 -> 522 s, d15112 1048 -> 665 s, d18512
  1443 -> 991 s, pla33810 1669 -> 947 s (reference 2da2334).
- Qualite de Nagata a pop 100 (la meme pour les deux) : optimum atteint sur 65 instances ; ecarts notables
  sur fl1577 (0,71 %), fl3795 (0,31 %) et u1817 (0,11 %) (instances en grappes), les autres sous 0,05 %.
  linhp318 : l'optimum de `solutions` est celui du chemin hamiltonien, pas du tour (42029 = optimum de lin318).

**Branche sans-g7** (sans option, meme banc, instances jusqu'a 6000 villes) : 75 / 76 trajectoires identiques
au code d'origine ; kroB200 identique a master (le code d'origine y plante). Avec `--2opt-rapide --hilbert`,
trajectoire identique a celle de master sur fl1577, d1291 et u1817. Tests unitaires : OK.

## Qualite (pop 100, 30 enfants, graines 1 a 3) : ecart a l'optimum et temps total

| etiquette (commit, options) | rl11849 (opt 923288) | usa13509 (opt 19982859) | d18512 (opt 645238) | pla33810 (opt 66048945) |
|---|---|---|---|---|
| c01_origine (015dfbe+fab2295, graine 1111) | 0,004 % ; 303 s | 0,002 % ; 687 s | 0,000 % ; 1443 s | - |
| b_nagata (interface, sans option) | 0,000-0,004 % ; 235-278 s | 0,006-0,008 % ; 516-555 s | 0,001-0,003 % ; 1164-1418 s | 0,016-0,024 % ; 1679-1832 s |
| d_2opt (774f3c4, --2opt-rapide) | 0,004-0,007 % ; 143-170 s | 0,001-0,005 % ; 353-395 s | | |
| d_g7 (71efa0e, --2opt-rapide --g7) | **0,58-1,07 %** ; 195-228 s | **0,13-0,29 %** ; 510-679 s | | |
| d_g7min5 (71efa0e, --2opt-rapide --g7-min 5) | **0,26-0,34 %** ; 178-223 s | **0,02-0,07 %** ; 466-494 s | | |
| d_hilbert (8e84a38, --2opt-rapide --hilbert) | 0,003-0,007 % ; 111-122 s | 0,002-0,008 % ; 235-272 s | | |

- Les commits exacts ont la qualite de b_nagata (meme trajectoire), en moins de temps.
- --rand30 ne change rien en dessous de 32768 villes (rl11849, usa13509, d18512) ; pla33810 seule est
  concernee (generation 0 : -0,06 %).
- --2opt-rapide et --hilbert : qualite dans le bruit de Nagata, temps total -35 a -55 % (exact + options).
- G7 regresse, meme sans abandon d'enfants (le recollage retombe sur les rangs de Nagata) : il reste une
  option, desactivee par defaut. --graph n'a ete teste que pour la validite (d1291).
