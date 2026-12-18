# GA-EAX

> **About this fork.** Fork of [nagata-yuichi/GA-EAX](https://github.com/nagata-yuichi/GA-EAX). Only
> `GA_EAX_1.0/Large` is modified, one change per commit: bug fixes, command-line options, and speed-ups that
> keep the search trajectory unchanged (identical on 82 of 83 TSPLIB instances, up to 33,810 cities; on the
> last one, kroB200, the original code crashes intermittently). Non-exact speed-ups are optional and off by
> default.
> Documentation: [English](GA_EAX_1.0/Large/README.en.md), [French](GA_EAX_1.0/Large/README.md).
> Measurements (in French): [BILAN.md](GA_EAX_1.0/Large/tests/resultats/BILAN.md).

> **License.** The original code by Yuichi Nagata and the changes made in this fork are both under the MIT license
> (see [LICENSE](LICENSE)).
>
> **Third-party data.** The TSPLIB instances included for testing are not covered by the MIT license: see
> [their origin and terms](GA_EAX_1.0/Large/tests/instances/README.md).

> [!IMPORTANT]
> **AI disclosure.** All the changes made in this fork (code, tests, measurement scripts, documentation, commits
> and commit messages) were written by an AI, Claude (Anthropic), using Claude Code. The work was guided by
> Coupvent des Graviers, who set the goals, the method and the constraints, and made the decisions.
> Yuichi Nagata's original code predates this work and is not concerned. Yuichi Nagata is not involved in this
> fork. As with the original code, it comes without any warranty (see [LICENSE](LICENSE)): check the results
> before relying on them.

A genetic algorithm using Edge Assembly Crossover for the traveling salesman problem.

This repository contains the C++ code for the following paper: <br>
Yuichi Nagata and Shigenobu Kobayashi, A Powerful Genetic Algorithm Using Edge Assembly Crossover for the Traveling Salesman Problem, INFORMS Journal on Computing, Vol. 25, No. 2, pp. 346–363 (2013) [[link]](https://pubsonline.informs.org/doi/abs/10.1287/ijoc.1120.0506)

This GA is known as one of the most powerful heuristic algorithms for the traveling salesman problem. The original source code was distributed as supplementary material to the paper. It is no longer available on the journal site; it is now preserved in the [original repository](https://github.com/nagata-yuichi/GA-EAX) by Yuichi Nagata, and this fork builds upon that work.

# Usage and description of each file

See the README file in GA_EAX_1.0.
