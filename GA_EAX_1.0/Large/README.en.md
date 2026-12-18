# eax-fork: Nagata's GA-EAX (Large version), changed one step at a time

[Version française](README.md)

Fork of [nagata-yuichi/GA-EAX](https://github.com/nagata-yuichi/GA-EAX) (Yuichi Nagata, MIT license, see
[`LICENSE`](../../LICENSE)), `Large` version (distances computed on the fly, O(n·k) memory). The history starts
from Nagata's commits; each following commit makes a single change, and its message says what it does, why, and
which test it passes. Original documentation: [`README`](../README).
Commit messages, code comments and most of the messages printed by the scripts are in French.

**`sans-g7` branch** ("without G7"): the `main` branch without the `--g7`, `--g7-min` and `--graph` options (graph
of the mutual 7 nearest neighbors). G7 was only tuned on TSP Art instances (Mona Lisa) and degrades the results
on TSPLIB (rl11849 +0.6 to 1.1 %, usa13509 +0.1 to 0.3 %): use this branch wherever the 7 nearest neighbors are
not enough. It keeps the exact mode (without options: Nagata's trajectory), `--2opt-rapide`, `--rand30` and
`--hilbert`, and receives the same fixes as `main`.

**No `Normal` version here.** The original `README` describes two versions and recommends `Normal`, which was faster
at the time. This fork only keeps `Large`, which has been sped up: `Normal` is now probably the slower of the two,
except perhaps on a few small instances, where the difference should be small in absolute terms. Total time measured
on one machine (population 100, 30 offspring): pr1002, 3.5 s with `Normal` and 3.0 s with `Large`; fnl4461, about 50 s
and 30 s. If needed, `Normal` is in [Yuichi Nagata's repository](https://github.com/nagata-yuichi/GA-EAX/tree/main/GA_EAX_1.0/Normal).

## License

Yuichi Nagata's original code and the changes made in this fork are under the MIT license (see
[`LICENSE`](../../LICENSE)). The TSPLIB instances are not covered (see [Instances](#instances)).

## Use of AI

**All the changes in this fork (code, tests, measurement scripts, documentation, commits and commit messages)
were written by an AI, Claude (Anthropic), using Claude Code.** The work was guided by Coupvent des Graviers:
goals, method, constraints and decisions. Every commit of the fork carries a `Co-Authored-By: Claude` line.

Yuichi Nagata's original code predates this work and is not concerned; Yuichi Nagata is not involved in this
fork. Like the original code, it comes without any warranty (see `LICENSE`): check the results before relying
on them.

## Building

```bash
./build.sh                 # jikken.exe, g++ from the PATH (or the CXX variable), -O3
./build.sh other.exe       # another output name
```

A C++17 compiler is required. Developed and tested on Windows with g++ 14.2 (MinGW-w64) and Git Bash. The exact
mode reproduces the original code compiled on Windows: the Windows `rand()` generator is written in `rand.h`, so the
sequence is the same on other systems (not tested).

## Usage

```
jikken.exe <trials> <prefix> <N_pop> <N_ch> <instance.tsp> [initial population]
```

Output: `<prefix>_Result` (one line per trial), `<prefix>_BestSol` (best tour of each trial), and on standard
output one line `generation: best average t=<seconds>` per generation.

Options (after the five arguments; an argument that is not an option is the initial population):

| option | effect |
|---|---|
| `--seed N` | random seed (default 1111, as in the original code) |
| `--max-gen N` | stop the trial after N generations (0: no limit) |
| `--time-limit S` | stop the trial after S seconds of wall-clock time (initialization included; 0: no limit) |
| `--write-pop` | write the final population of each trial to `<prefix>_POP_<trial>` |
| `--checkpoint-interval S` | every S seconds: best tour to `<prefix>_Checkpoint.tour`, one line to `.log` |
| `--pop-snapshot` | at each checkpoint, also write the population to `<prefix>_POP_snapshot` (previous one: `.prev`) |
| `--start-stage2` | start at Stage II (Block2), to resume from a saved population |

Non-exact options (the trajectory differs from the original code; none is on by default):

| option | effect |
|---|---|
| `--2opt-rapide` | 2-opt of the initial population without the search for active cities (O(N^2) in Nagata's code) |
| `--rand30` | 30-bit `Rand() % n` draws when n > 32768 (identical to Nagata's below that) |
| `--hilbert` | cities renumbered along a Hilbert curve (memory locality); files keep the original numbering; implies `--rand30` |

Without options, the program follows exactly the trajectory of the original code (see Tests). One exception, from
137 children per generation: the original stopping rule could never trigger (endless run); it is fixed. The measurements
for each option are in the commit messages and in `tests/resultats/qualite.csv`.

## Tests

The scripts are written in bash (Git Bash); `valide.py` requires Python 3 (`PY` variable, default `python`).
Output goes to `tests/sorties/` (ignored by git).

### Trajectory (exact changes)

```bash
tests/trajectoire.sh jikken.exe            # compare with tests/references/nagata/
tests/trajectoire.sh jikken.exe --maj      # rewrite the references (only for an intended change)
PARA=1 tests/trajectoire.sh jikken.exe     # one process at a time
tests/trajectoire.sh jikken.exe --jeu other -- --option   # another set of references, options passed to jikken
```

On fl1577, pr1002, d1291, u1817 (EUC_2D), dsj1000 (CEIL_2D) and att532 (ATT): two full trials, population 100,
30 children, fixed seed. The `generation: best average` lines, the trial results and the two best tours (city by
city) must be identical to the reference, written with the original code as compiled in the commit "Compilation
MinGW"; those of dsj1000 and att532 were written with the commit that adds CEIL_2D and ATT, since the original
code only reads EUC_2D. Each best tour also goes through the validity test. Takes about 40 s.

### Validity

```bash
python tests/valide.py tests/instances/d1291.tsp output_BestSol [other tour files]
```

For each tour: it must be a permutation of 1..N, and its length, recomputed in Python independently of the
program (EUC_2D, CEIL_2D, ATT), must equal the reported length.

### Uninitialized memory

```bash
PARA=1 tests/memoire.sh [--motifs "0x01 0xFF 0x5A"] [--instances "att532 d1291 fl1577"]
```

Rebuilds the program with `tests/memoire/remplir.cpp`, which fills all memory allocated by `new` with a byte
pattern, then runs the trajectory test for each pattern. A trajectory that changes with the pattern reads
uninitialized memory (this is how `fBest_Num_E` and column 100 of `fEdgeFreq` were found).

### Whole program

```bash
tests/robustesse.sh
```

Runs the whole program with a forbidden memory page right after, then right before each block from `new` (Windows): any
access outside an array stops it. Also checks the exit code when a result cannot be written, and that, with several
trials, an initial population that the run would overwrite is refused.

### Unit tests

```bash
tests/unitaires/lancer.sh
```

Compiles each `tests/unitaires/*.cpp` with the fork's sources and runs it on the small instances of
`tests/instances/`:
- `parents_identiques`: crossover of two identical parents (no AB-cycle);
- `croisement_petits`: random crossovers on 5 to 160 cities, with memory guards: offspring tour, length, ranks and
  edge frequencies exact, no write outside the arrays;
- `voisins`: neighbor lists built with the grid identical to the original loop (cities, order, distances);
- `segments_2opt`: 2-opt moves on 2 to 400 cities, checked against a reversal done on a plain array;
- `evaluateur`: tours written and read back, invalid tours rejected, lengths beyond 2^30, flattened instances;
- `sauvegardes`: population read back, previous save intact when a write fails, missing output directory;
- `rand_ucrt`: inline `Rand()` identical to the Windows `rand()` (4 seeds x 1e7 draws);
- `deux_opt`: valid tours, share of local optima and mean length of the initial 2-opt, for Nagata's `Sub()` and
  `--2opt-rapide`.

### Timing

```bash
tests/temps.sh [--instance rl11849] [--gen 300] [--pop 100] [--tours 1] EXE1 [EXE2 ...] [-- options]
```

Runs the executables one after the other (same load) and gives, for each, the time spent reading the instance,
initializing (2-opt of the population, time of generation 0) and in the EAX part (generations 0 to G), and
whether the trajectory is identical to that of the first one. The options are passed to all of them.

### Non-regression on TSPLIB

```bash
TSPLIB=/path/to/tsplib tests/tsplib.sh --ref bins/c01_origine.exe --ref-autres bins/t/2da2334.exe jikken.exe [--max-n 40000] [--instances "a b"]
```

All the EUC_2D, CEIL_2D and ATT instances of the `$TSPLIB` folder (`.tsp` files and the `solutions` file) up to
`--max-n` cities: one full trial, population 100, 30 children, seed 1111, for the reference and for the tested
executable; full trajectory compared (generation lines, result, best tour), tour validity, gap to the optimum.
The EUC_2D reference is the original code as compiled in `fab2295`; CEIL_2D and ATT, which the original code
computes incorrectly, are compared with another executable (`--ref-autres`). Completed runs are kept in
`tests/sorties/tsplib/` and are not run again unless the executable is newer. Up to 33810 cities: 6445 s of runs for the reference, 4077 s for
main, about 1 h with 3 processes.

### Quality (non-exact changes, and timing)

```bash
tests/qualite.sh jikken.exe LABEL [--graines "1 2 3"] [--instances "rl11849 usa13509"] [--pop 100] [--max 3] [-- options]
```

Default: rl11849, usa13509, d18512 and pla33810 (CEIL_2D), seeds (`--graines`) 1 to 3, population 100,
30 children. Adds one line per run to `tests/resultats/qualite.csv` (length, gap to the optimum given in
`tests/optima.txt`, generations, times) and prints a summary per instance. At most 3 runs in parallel.

### Instances

The TSPLIB instances are third-party data, **not covered by the repository's MIT license**: see
[`tests/instances/README.md`](tests/instances/README.md) for their origin and terms.

`tests/instances/`: copies of TSPLIB instances, normalized to the `KEYWORD : value` format expected by the
original parser:

```bash
sed -E 's/^([A-Z_]+)[ \t]*:[ \t]*/\1 : /' $TSPLIB/X.tsp > tests/instances/X.tsp
```
