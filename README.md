# Rubik's Cube Solver (C++)

[![CI](https://github.com/ThedRk1607/Rubik-s-Cube-Solver-Cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/ThedRk1607/Rubik-s-Cube-Solver-Cpp/actions/workflows/ci.yml)

A Rubik's Cube solver implemented with three cube representations and four search
algorithms, including an IDA* solver backed by a corner pattern database.

## Features

**Cube representations** ( interchangeable, verified to stay in sync by tests):

- `RubiksCube3dArray` — 3D array model
- `RubiksCube1dArray` — flattened 1D array model
- `RubiksCubeBitboard` — bitboard model (each face packed into a `uint64_t`, fastest)

**Solvers:**

| Solver   | Approach                                                        | Best for                     |
|----------|-----------------------------------------------------------------|------------------------------|
| DFS      | Depth-bounded depth-first search                                | Very light scrambles (≤ 6)   |
| BFS      | Breadth-first search with back-pointer map (optimal)            | Light scrambles (≤ 7)        |
| IDDFS    | Iterative deepening DFS (optimal, low memory)                   | Light scrambles (≤ 7)        |
| IDA*     | A* with iterative deepening + corner pattern database heuristic | Real scrambles (20+ moves)   |

**Pattern database:** a corner pattern database (88,179,840 entries = 8!/2 even
corner permutations × 3^7 orientations, 2 states per byte) built by BFS to
depth 8 and persisted to disk with a nibble-based compression scheme.

## Build

Requires CMake ≥ 3.20 and a C++17 compiler.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Run

```bash
./build/rubiks_cube_solver
```

Interactive menu: print the cube, apply moves (`R U R' U2 F` syntax), shuffle,
and solve with any of the four algorithms. On first use of IDA* the corner
pattern database is built automatically into `Databases/cornerDB.txt` next to
the project — the solver locates it relative to the executable, so it can be
launched from any directory.

## Example session

```
Choose: 3
Number of random moves: 13
Shuffled with: B' U' R2 L2 F' U2 L F2 R U' F2 D2 B L'

Choose: 7
Solution (9 moves): L U2 D R F U' R' B' U
```

The printed cube after solving is restored to the solved state (also asserted
by the solvers themselves):

```
       W W W
       W W W
       W W W

G G G  R R R  B B B  O O O
G G G  R R R  B B B  O O O
G G G  R R R  B B B  O O O

       Y Y Y
       Y Y Y
       Y Y Y
```

## Performance

Measured on an Apple Silicon MacBook Air, Release build (`-O2`):

| Operation | Time |
|---|---|
| Building the depth-8 corner pattern database (one-time, 44 MB) | ~60 s |
| Loading the database from disk | instant (page-cached) |
| IDA* solving a 13-move scramble, end-to-end | 0.05 – 2 s depending on scramble |
| BFS / IDDFS on light scrambles (≤ 6 moves) | milliseconds |

## Tests

```bash
./build/rubiks_cube_tests
```

The suite verifies that all three cube representations agree after random move
sequences, that every move/invert pair restores the state, that DFS/BFS/IDDFS
solve shuffled cubes, and that the pattern database round-trips through disk
and lets IDA* solve scrambles. `rubiks_cube_bisect` is a diagnostic
tool that pinpoints the first move on which the cube models disagree.

CI runs the suite in quick mode (`CI_QUICK=1`: depth-5 database, shallow IDA*
checks) and finishes in under a minute. The default local run builds the full
depth-8 database (~1 min) and also verifies IDA* on 9- and 13-move scrambles.

## Project structure

```
Model/              Cube representations and shared base class
Solver/             DFS, BFS, IDDFS, IDA* solver templates
PatternDatabases/   Pattern database, nibble array, permutation indexer
tests/              Test suite and divergence bisect tool
Databases/          Generated pattern database (created on first run)
```

## Acknowledgements

This project was built while studying search algorithms and pattern databases;
the initial structure was adapted from Lakshya Mittal's rubiks-cube-solver
tutorial series, then ported to macOS/clang, debugged and extended with a test
suite and an interactive CLI.
