This is a full Chess Game, including Singleplayer, Multiplayer, and the ability to play against a Chess bot made from scratch

Build:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Test

```
ctest --test-dir build -C Release -V
```
## Performance

For the current testing suite (using a Ryzen 7 + 16GB RAM). Note that this is only basic move counting.

### --- Initial Status (28/11/26) ---

1: [perft | startpos | depth 6] 119060324 nodes in 10.2463s (11.6198 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 17.4419s (11.1049 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 10.4118s (10.9143 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 7.72706s (11.5083 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 12.2683s (11.5957 MNPS)

### --- Return moveCount.size() at depth 1 in countMoves (easy fix) ---
This gave roughly a 40% speedup

1: [perft | startpos | depth 6] 119060324 nodes in 7.9545s (14.9677 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 12.9231s (14.988 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 7.51702s (15.1174 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 5.67341s (15.674 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 9.20232s (15.4591 MNPS)

### --- Check for legality of move inside move generation ---
Also determined if the generation should be legal or pseudo-legal at compile time, to avoid branching

1: [perft | startpos | depth 6] 119060324 nodes in 7.84076s (15.1848 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 12.2902s (15.7598 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 7.54569s (15.0599 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 5.52289s (16.1012 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 9.07993s (15.6675 MNPS)

### --- Made move generation static, instead of one object per node ---

1: [perft | startpos | depth 6] 119060324 nodes in 7.87042s (15.1276 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 12.411s (15.6064 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 7.15551s (15.8811 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 5.381s (16.5258 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 8.94197s (15.9093 MNPS)


### --- VerySleepy Analysis ---

Found out that isSquareAttacked consumed 35% of my CPU time, so it was optimized. Now:

1: [perft | startpos | depth 6] 119060324 nodes in 5.09453s (23.3702 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 7.74226s (25.0173 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 5.06637s (22.4298 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 3.69598s (24.06 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 5.82204s (24.4348 MNPS)


### -- Rework of aggregate table computation --

1: [perft | startpos | depth 6] 119060324 nodes in 4.58075s (25.9915 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 7.22626s (26.8037 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 4.45847s (25.488 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 3.2871s (27.0528 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 5.79782s (24.5368 MNPS)

### --- Rework entire move generation ---
Avoid relying on isLegal() checks, and instead work backwards

1: [perft | startpos | depth 6] 119060324 nodes in 1.0085s (118.057 MNPS)

2: [perft | kiwipete | depth 5] 193690690 nodes in 1.40766s (137.598 MNPS)

3: [perft | randomPosition1 | depth 5] 113637574 nodes in 0.859557s (132.205 MNPS)

4: [perft | randomPosition2 | depth 5] 88925224 nodes in 0.654603s (135.846 MNPS)

5: [perft | randomPosition3 | depth 5] 142260067 nodes in 1.02819s (138.36 MNPS)

# Count has been optimized, now to optimize search

### initial version (after all aforementioned changes)

6: [search | startpos] 8.19071s DEPTH ACHIEVED: 8

7: [search | kiwipete] 20.9845s DEPTH ACHIEVED: 6

8: [search | randomPosition1] 9.41322s DEPTH ACHIEVED: 6

9: [search | randomPosition2] 12.9571s DEPTH ACHIEVED: 6

10: [search | randomPosition3] 11.2529s DEPTH ACHIEVED: 6

### --- adding quiesce

6: [search | startpos] 2.6686s DEPTH ACHIEVED: 6

7: [search | kiwipete] 2.18656s DEPTH ACHIEVED: 3

8: [search | randomPosition1] 19.6534s DEPTH ACHIEVED: 5

9: [search | randomPosition2] 3.22065s DEPTH ACHIEVED: 4

10: [search | randomPosition3] 30.6582s DEPTH ACHIEVED: 5
# Older versions

## Chess Engine (Python Prototype)

![status: archived](https://img.shields.io/badge/status-archived-lightgrey.svg)
![language: Python](https://img.shields.io/badge/language-Python-blue.svg)

> ⚠️ **Note:** This repository is an old prototype of my chess engine.
> The active C++ version can be found [here](https://github.com/Voranto/Chess-Part-1).

## Chess Engine (C++ Prototype)

![status: archived](https://img.shields.io/badge/status-archived-lightgrey.svg)

> ⚠️ **Note:** This repository is an old prototype of my chess engine.
> The active C++ version can be found [here](https://github.com/Voranto/Chess-Part-2).
