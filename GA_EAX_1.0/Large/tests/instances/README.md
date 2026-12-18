# Test instances: origin and terms / Instances de test : provenance et conditions

## English

**The MIT license of this repository covers the code. It does not cover the TSPLIB data listed below**, which
belongs to third parties.

Twelve of these files come from [TSPLIB](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/), the library of
traveling salesman problem instances maintained by Gerhard Reinelt (Heidelberg University). Their content is that
of the [official files](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/) (compared on 2026-12-18);
only whitespace and line endings were changed, for the original parser. The names and comments in the headers
are kept.

Terms: we found no license on the official site, its FAQ or its documentation. The
[CMU AI Repository](https://www.cs.cmu.edu/Groups/AI/util/areas/genetic/ga/test/tsp/0.html) states, for version 1.2
(1992): "TSPLIB can be freely distributed for research purposes." The copies are included here only to reproduce
the tests. For any other use, refer to the official source and its maintainer. Rights holders who want a file
removed can open an issue.

## Francais

**La licence MIT de ce depot couvre le code. Elle ne couvre pas les donnees TSPLIB listees ci-dessous**, qui
appartiennent a des tiers.

Douze de ces fichiers viennent de [TSPLIB](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/), la
bibliotheque d'instances du voyageur de commerce tenue par Gerhard Reinelt (universite de Heidelberg). Leur contenu
est celui des [fichiers officiels](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/) (comparaison du
18/12/2026) ; seuls les espaces et les fins de ligne ont change, pour le parseur d'origine. Les noms et
commentaires des en-tetes sont conserves.

Conditions : nous n'avons trouve aucune licence sur le site officiel, dans sa FAQ ni dans sa documentation. Le
[CMU AI Repository](https://www.cs.cmu.edu/Groups/AI/util/areas/genetic/ga/test/tsp/0.html) indique, pour la
version 1.2 (1992), une libre distribution a des fins de recherche. Les copies ne sont ici que pour reproduire les
tests. Pour tout autre usage, voir la source officielle et son responsable. Un ayant droit qui souhaite le retrait
d'un fichier peut ouvrir une issue.

## Files / Fichiers

| file / fichier | description and credit in the header / description et credit de l'en-tete |
|---|---|
| [att532](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/att532.tsp.gz) | 532-city problem (Padberg/Rinaldi) |
| [d1291](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/d1291.tsp.gz) | Drilling problem (Reinelt) |
| [d18512](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/d18512.tsp.gz) | Bundesrepublik Deutschland (mit Ex-DDR) (Bachem/Wottawa) |
| [dsj1000](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/dsj1000.tsp.gz) | Clustered random problem (Johnson) |
| [fl1577](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/fl1577.tsp.gz) | Drilling problem (Reinelt) |
| [kroA100](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/kroA100.tsp.gz) | 100-city problem A (Krolak/Felts/Nelson) |
| [pla33810](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/pla33810.tsp.gz) | Programmed logic array (Johnson) |
| [pr1002](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/pr1002.tsp.gz) | 1002-city problem (Padberg/Rinaldi) |
| [rl1889](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/rl1889.tsp.gz) | 1889-city TSP (Reinelt) |
| [rl11849](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/rl11849.tsp.gz) | 11849-city TSP (Reinelt) |
| [u1817](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/u1817.tsp.gz) | Drilling problem (Reinelt) |
| [usa13509](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/tsp/usa13509.tsp.gz) | Cities in the continental US (contributed by David Applegate and Andre Rohe) |
| grille1660 | not from TSPLIB: synthetic grid made for this fork / hors TSPLIB : grille synthetique creee pour ce fork |

The instances at the root of `GA_EAX_1.0/Large` and `GA_EAX_1.0/Normal` (att532, eil101, fnl4461, rat575, usa13509)
come from the original GA-EAX repository; they also bear TSPLIB names. / Les instances a la racine de
`GA_EAX_1.0/Large` et `GA_EAX_1.0/Normal` viennent du depot GA-EAX d'origine ; elles portent aussi des noms de
TSPLIB.

Reference: G. Reinelt, "TSPLIB - A Traveling Salesman Problem Library", ORSA Journal on Computing, 3(4), 376-384, 1991.
