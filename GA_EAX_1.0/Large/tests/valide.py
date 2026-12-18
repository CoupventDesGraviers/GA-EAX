"""Validite des tours ecrits par jikken (<prefixe>_BestSol, _POP_n, _Checkpoint.tour).

usage : python valide.py instance.tsp fichier_de_tours [...]

Pour chaque tour du fichier (ligne "N longueur" puis N villes numerotees 1..N) :
  - permutation de 1..N ;
  - longueur recalculee ici, independamment du programme, egale a la longueur annoncee.
Types de distance : EUC_2D, CEIL_2D, ATT (definitions TSPLIB). Code de sortie 0 si tout est valide, 1 sinon.
"""
import math
import re
import sys


def lire_instance(chemin):
    entete, coords = {}, []
    with open(chemin) as f:
        lignes = iter(f)
        for ligne in lignes:
            ligne = ligne.strip()
            if ligne.startswith("NODE_COORD_SECTION"):
                break
            m = re.match(r"([A-Z_]+)\s*:\s*(.*)", ligne)
            if m:
                entete[m.group(1)] = m.group(2).strip()
        n = int(entete["DIMENSION"])
        for ligne in lignes:
            p = ligne.split()
            if not p or p[0] == "EOF":
                break
            coords.append((float(p[1]), float(p[2])))
            if len(coords) == n:
                break
    assert len(coords) == n, "coordonnees incompletes"
    return entete.get("EDGE_WEIGHT_TYPE", "EUC_2D"), coords


def distance(kind):
    if kind == "EUC_2D":
        return lambda a, b: int(math.sqrt((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) + 0.5)
    if kind == "CEIL_2D":
        return lambda a, b: int(math.ceil(math.sqrt((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2)))
    if kind == "ATT":
        def att(a, b):
            r = math.sqrt(((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) / 10.0)
            t = int(r)
            return t + 1 if t < r else t
        return att
    raise SystemExit("type de distance non pris en charge : " + kind)


def lire_tours(chemin):
    mots = open(chemin).read().split()
    i = 0
    while i < len(mots):
        n, val = int(mots[i]), int(mots[i + 1])
        if n < 1:
            raise ValueError(f"nombre de villes {n}")
        yield n, val, [int(v) for v in mots[i + 2:i + 2 + n]]
        i += 2 + n


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    kind, coords = lire_instance(sys.argv[1])
    d = distance(kind)
    n = len(coords)
    ok = True
    for fichier in sys.argv[2:]:
        nb = 0
        bon = True
        try:
            tours = list(lire_tours(fichier))
        except (OSError, ValueError, IndexError) as e:
            print(f"{fichier} : illisible ({e})")
            ok = False
            continue
        for k, (nn, val, tour) in enumerate(tours):
            nb += 1
            if nn != n or len(tour) != n or sorted(tour) != list(range(1, n + 1)):
                print(f"{fichier} tour {k} : PAS une permutation de 1..{n}")
                bon = False
                continue
            p = [coords[v - 1] for v in tour]
            lg = sum(d(p[i], p[i + 1]) for i in range(n - 1)) + d(p[-1], p[0])
            if lg != val:
                print(f"{fichier} tour {k} : longueur annoncee {val}, recalculee {lg}")
                bon = False
        if nb == 0:
            print(f"{fichier} : aucun tour")
            bon = False
        elif bon:
            print(f"{fichier} : {nb} tour(s) valides ({kind}, {n} villes)")
        ok = ok and bon
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
