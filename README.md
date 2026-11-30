# 3D Bin Packing Solver

A C++ implementation of geometric algorithms and optimization heuristics for three-dimensional packing.

The project focuses on placement heuristics, efficient spatial collision queries, and reproducible evaluation of solution quality and runtime.

**Status:** Work in progress.

## Problem Description

Given a set of rectangular boxes and a single rectangular container, the objective is to maximize the total volume of packed boxes.

Boxes can be rotated orthogonally. Each packed box must be entirely inside the container and must not overlap any other packed box. Face, edge and corner contacts are allowed.

The current solver considers geometric constraints only. Physical constraints such as stability and weight distribution are planned extensions.

## Implemented Algorithms

All construction heuristics currently process boxes in decreasing order of volume.

| Algorithm | Description |
|---|---|
| `greedyNaive` | First feasible placement among candidate positions and box orientations. |
| `greedyExtremePoints` | Evaluates feasible placements using a configurable geometric score and selects the best candidate. |
| `beamSearch` | Keeps up to a configurable number of partial packings at each iteration, ranked first by packed volume (descending), then by geometric score (ascending). |

The beam search evaluates candidate extensions before copying partial packing states and materializes only the selected extensions. A box is skipped in a branch only if no feasible placement is found. Both scored heuristics share candidate generation, geometric scoring and packing-state updates.

### Extreme-point generation

- `Adjacent`: generates candidate points adjacent to newly placed boxes.
- `Projected`: generates candidate points using projections onto existing boxes and container boundaries.
- `Combined`: uses both strategies.

### Geometric scoring functions

The greedy extreme-point heuristic and beam search share the same seven scoring functions. All scores are minimized, and each can be updated in constant time after a candidate placement.

| Score | Criterion |
|---|---|
| `boundingBoxVolume` | Volume of the origin-anchored bounding box of the resulting packing. |
| `boundingBoxSurface` | Surface area of that bounding box. |
| `maxHeight` | Maximum height of the resulting packing. |
| `weightedBottom` | Sum of box volumes multiplied by their bottom heights. |
| `weightedTop` | Sum of box volumes multiplied by their top heights. |
| `weightedCenterHeight` | Sum of box volumes multiplied by their center heights. |
| `weightedDistanceToOrigin` | Sum of box volumes multiplied by the sum of their placement coordinates (x + y + z). |

The weighted scores are volume-weighted, not mass-weighted. With the current selection rule, beam search of width 1 is equivalent to the corresponding greedy extreme-point heuristic, assuming identical tie-breaking and arithmetic.

## Technical Features

- Orthogonal box orientations, containment checks and axis-aligned collision detection.
- Dynamic AABB (Axis-Aligned Bounding Box) tree for collision queries.
- Greedy tree insertion based on bounding-box surface-area enlargement.
- Height-based tree balancing through rotations, using surface area as a tie-breaker.
- Independent packing validation.
- Copyable packing states and bounded selection of beam-search extensions.
- JSON instance input and packing/metrics output.
- 3D visualization, automated tests and reproducible benchmarks.

## Project Structure

```text
3d-packing/
├── CMakeLists.txt
├── include/
│   ├── algorithms/
│   ├── evaluations/
│   ├── geometry/
│   ├── io/
│   └── Checker.hpp
├── src/
│   ├── algorithms/
│   ├── evaluations/
│   ├── geometry/
│   ├── io/
│   ├── Checker.cpp
│   └── main.cpp
├── visualization/
│   └── visualization.py
├── tests/
├── instances/
├── results/
└── benchmarks/
```

## Requirements

- C++20-compatible compiler
- CMake 3.20 or later
- nlohmann/json
- GoogleTest (fetched by CMake for the tests)
- Python 3.10 or later for the benchmark scripts
- Matplotlib for visualization and pandas for benchmark analysis

## Build

```bash
git clone <repository-url>
cd 3d-packing

cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
```

## Run

Run the baseline solver and write a packing result to a JSON file:

```bash
./build/release/packing_solver instances/tiny.json greedyNaive results/greedyNaive_result.json
```

Run the greedy extreme-point heuristic by passing a geometric score name followed by an extreme-point strategy:

```bash
./build/release/packing_solver instances/tiny.json weightedCenterHeight results/greedy_result.json Combined
```

Run beam search with a strategy, a strictly positive beam width and a geometric score:

```bash
./build/release/packing_solver instances/tiny.json beamSearch results/beam_result.json Combined 5 weightedCenterHeight
```

Compare the algorithms on a single instance:

```bash
./build/release/packing_solver instances/tiny.json compare
```

### Benchmark mode

Benchmark mode writes performance and solution-quality metrics instead of a packing result:

```bash
./build/release/packing_solver benchmark instances/tiny.json greedyNaive results/metrics.json
./build/release/packing_solver benchmark instances/tiny.json weightedCenterHeight results/metrics.json Combined
./build/release/packing_solver benchmark instances/tiny.json beamSearch results/metrics.json Combined 5 weightedCenterHeight
```

The input must be a valid JSON instance file. The runtime measures the packing algorithm, excluding instance loading, box sorting and subsequent packing validation.

## Visualization

The visualization script requires Python 3 and Matplotlib.

```bash
python3 visualization/visualization.py results/greedyNaive_result.json
```

The input must be a JSON packing result generated by the solver.

## Testing

Automated tests cover:

- Box containment, intersection detection and orthogonal rotations.
- Placement feasibility and input validation.
- AABB tree collision queries, including randomized comparisons against linear collision detection.
- AABB tree copy and move semantics.

Run the tests with:

```bash
ctest --test-dir build/release --output-on-failure
```

## Benchmarks

The benchmark suite contains 90 reproducibly generated instances, covering:

- Six families: uniform, homogeneous, heterogeneous, elongated, flat and perfect packings.
- Three instance sizes: 50, 200 and 1,000 boxes.
- Five random seeds per family and size.

By default, the benchmark runner tests the baseline and all seven geometric scores combined with the three extreme-point strategies: 22 configurations and 1,980 runs across the 90 instances. Beam search is included only when beam widths are specified.

To generate instances, run the benchmarks and analyze the results:

```bash
python3 benchmarks/generate_instances.py
python3 benchmarks/run_benchmarks.py
python3 benchmarks/analyze_results.py
```

To compare all scores with several beam widths on 200-box instances using the combined extreme-point strategy:

```bash
python3 benchmarks/run_benchmarks.py \
    --sizes 200 \
    --strategies Combined \
    --beam-widths 1 2 5 10 \
    --output benchmarks/results_geometric_scores.csv

python3 benchmarks/analyze_results.py \
    --input benchmarks/results_geometric_scores.csv
```

This produces 1,080 runs (30 instances × 36 configurations). Use `--families`, `--sizes` and `--strategies` to restrict the instance set and strategies. Use `--geometric-scores` (or `--scores`) to restrict the scores for both scored heuristics. The baseline is always included.

For example, to focus on two geometric scores:

```bash
python3 benchmarks/run_benchmarks.py --sizes 200 --strategies Combined \
    --beam-widths 1 2 5 10 --scores weightedCenterHeight boundingBoxVolume \
    --output benchmarks/results_selected_scores.csv
```

The CSV stores the algorithm (`greedyNaive`, `greedyExtremePoints` or `beamSearch`), strategy, beam width and geometric score separately. Greedy runs have beam width 0, and the baseline has no geometric score (`-`). The analysis script also accepts historical CSV formats and maps former greedy score names to their corresponding unified scores.

### Metrics

- Volume utilization and number of packed and unpacked boxes.
- Solver runtime and packing validity.
- Number of placement attempts and candidate extreme points.
- AABB tree height and average leaf depth.
- Number of collision queries and visited tree nodes.

### Collision-detection performance

Profiling identified collision detection as a major runtime bottleneck. Linear collision scans were replaced with a dynamic AABB tree, then height-based rotations were introduced to improve tree balance.

The following historical benchmark used the baseline and four greedy scores with three extreme-point strategies (13 configurations per instance). It reports the aggregate solver runtime across 390 runs for each instance size.

| Boxes per instance | Linear scan | AABB tree | Balanced AABB tree | Overall speedup |
|---:|---:|---:|---:|---:|
| 50 | 0.083 s | 0.085 s | 0.084 s | 0.98x |
| 200 | 3.606 s | 2.362 s | 2.182 s | 1.65x |
| 1,000 | 651.969 s | 166.825 s | 130.283 s | 5.00x |

All 1,170 packings were valid for each version, and the measured packing-quality metrics and placement-attempt counts remained unchanged across the three implementations.

The speedup is most significant on large instances. The balanced version includes additional search instrumentation, so these timings are indicative rather than a strictly controlled comparison of balancing alone.

### Geometric scores and beam search

An earlier experiment compared six geometric scores at beam widths 1, 2, 5 and 10 on 30 instances of 200 boxes (six families, five seeds), using the `Combined` strategy. All 870 runs, including the greedy baselines, produced valid packings. The table shows selected configurations from that experiment; it predates the addition of `weightedBottom` to beam search.

| Configuration | Mean volume utilization | Mean solver runtime |
|---|---:|---:|
| `greedyNaive` | 82.33% | 2.33 ms |
| `weightedTop`, greedy equivalent | 84.77% | 6.54 ms |
| `weightedCenterHeight`, beam width 1 | 85.31% | 6.95 ms |
| `weightedCenterHeight`, beam width 2 | 85.45% | 12.72 ms |
| `weightedCenterHeight`, beam width 5 | 85.45% | 30.44 ms |
| `weightedCenterHeight`, beam width 10 | 85.59% | 61.80 ms |

`weightedCenterHeight` achieved the highest mean utilization at every tested beam width. Increasing the beam width from 1 to 10 yielded a gain of approximately 0.28 percentage points at about 8.9 times the runtime. Wider beams did not consistently improve the solution on individual instances. These results motivate further work on the evaluation and selection of partial packings; they are specific to the tested instance set and configuration.

## Future Work

- Extend the existing separation of box ordering and placement decisions toward online and lookahead-based packing.
- Improve beam-search evaluation using remaining box volume, voluntary rejection and diversity among partial packings.
- Explore lookahead-based placement under configurable computational budgets.
- Investigate local search and other methods for improving existing solutions.
- Introduce physical constraints, particularly packing stability.

## Author

Pierre Hoppenot