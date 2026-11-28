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

--- Initial Status (28/11/26) ---

1: [perft | startpos | depth 6] 119060324 nodes in 10.2463s (11.6198 MNPS)
2: [perft | kiwipete | depth 5] 193690690 nodes in 17.4419s (11.1049 MNPS)
3: [perft | randomPosition1 | depth 5] 113637574 nodes in 10.4118s (10.9143 MNPS)
4: [perft | randomPosition2 | depth 5] 88925224 nodes in 7.72706s (11.5083 MNPS)
5: [perft | randomPosition3 | depth 5] 142260067 nodes in 12.2683s (11.5957 MNPS)

--- Return moveCount.size() at depth 1 (easy fix) ---
This gave roughly a 40% speedup

1: [perft | startpos | depth 6] 119060324 nodes in 7.9545s (14.9677 MNPS)
2: [perft | kiwipete | depth 5] 193690690 nodes in 12.9231s (14.988 MNPS)
3: [perft | randomPosition1 | depth 5] 113637574 nodes in 7.51702s (15.1174 MNPS)
4: [perft | randomPosition2 | depth 5] 88925224 nodes in 5.67341s (15.674 MNPS)
5: [perft | randomPosition3 | depth 5] 142260067 nodes in 9.20232s (15.4591 MNPS)

Older versions

# Chess Engine (Python Prototype)

![status: archived](https://img.shields.io/badge/status-archived-lightgrey.svg)
![language: Python](https://img.shields.io/badge/language-Python-blue.svg)

> ⚠️ **Note:** This repository is an old prototype of my chess engine.
> The active C++ version can be found [here](https://github.com/Voranto/Chess-Part-1).

# Chess Engine (C++ Prototype)

![status: archived](https://img.shields.io/badge/status-archived-lightgrey.svg)

> ⚠️ **Note:** This repository is an old prototype of my chess engine.
> The active C++ version can be found [here](https://github.com/Voranto/Chess-Part-2).
