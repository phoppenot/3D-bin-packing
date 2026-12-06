# 3D Bin Packing Solver

A C++20 implementation of constructive heuristics and beam search for single-container 3D packing, with an emphasis on efficient collision detection and reproducible algorithm comparisons.

<p align="center">
  <img src="docs/packing_example.png" alt="Packing example" width="450">
</p>

*Example: 31 of 50 boxes packed in a uniform synthetic instance (`uniform_50_0`), with 88.86% volume utilization, using the `weightedCenterHeight` greedy heuristic and the `Combined` extreme-point strategy.*

## Overview

Given a set of rectangular boxes and a rectangular container, the objective is to **maximize the total volume of packed boxes**. Boxes may be rotated orthogonally; packed boxes must lie entirely inside the container and must not overlap. Face, edge and corner contacts are allowed.

This is a research-oriented, work-in-progress solver for the geometric problem. Stability, load bearing, weight distribution and robotic execution constraints are not modeled. It does not claim optimality.

### Highlights

- Extreme-point placement with unique orthogonal orientations and configurable geometric scores.
- Dynamic, height-balanced axis-aligned bounding box (AABB) tree for collision detection, with a measured **5.0× speedup** over linear collision scans on the historical 1,000-box benchmark.
- Configurable beam search with lightweight candidate evaluation, bounded candidate selection, and optional Jaccard-distance-based diversification.
- Independent packing checker, GoogleTest unit tests, JSON input/output, 3D visualization and reproducible Python benchmark tooling.

## Build and quick start

Requirements: a C++20-compatible compiler (GCC or Clang), CMake 3.24 or later, and nlohmann/json. GoogleTest v1.17.0 is fetched by CMake when configuring the project (network access required on a fresh build). On Debian/Ubuntu, install the development dependencies, ensuring that the compiler and CMake meet the version requirements:

```bash
sudo apt install build-essential cmake nlohmann-json3-dev python3-venv
```

From the repository root:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j
ctest --test-dir build/release --output-on-failure
mkdir -p results
```

Run the greedy extreme-point heuristic, using the combined candidate-point strategy:

```bash
./build/release/packing_solver instances/medium.json \
    weightedCenterHeight results/greedy.json Combined
```

To visualize the packing (Python 3.10+ and Matplotlib):

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install matplotlib pandas
python3 visualization/visualization.py results/greedy.json
```

See [instances/README.md](instances/README.md) for the instance format and sample inputs. The CLI sorts boxes by decreasing volume before running the selected heuristic. The weight field is read but is not used as a physical constraint or geometric score weight.

## Algorithms

| Algorithm | Approach |
|---|---|
| `greedyNaive` | First feasible placement among candidate positions and orientations; adjacent points only. |
| Scored greedy (`greedyExtremePoints`) | Evaluates every feasible candidate for the current box and selects the one minimizing a geometric score. |
| `beamSearch` | Retains up to a configurable number of partial packings, ranking extensions by an evaluation function (higher is better), then by geometric score (lower is better). |

The scored greedy heuristic and beam search share candidate generation, collision checks and packing-state updates. All three are constructive algorithms: a box is skipped in a branch only if no feasible candidate placement is found.

### Extreme-point strategies

`Adjacent` generates points adjacent to a newly placed box; `Projected` projects candidate points onto existing boxes or container boundaries; `Combined` uses both. All candidate placements are checked for containment and collisions.

### Geometric scores (minimized)

| Score | Criterion |
|---|---|
| `boundingBoxVolume` | Volume of the origin-anchored bounding box of the packing. |
| `boundingBoxSurface` | Surface area of that bounding box. |
| `maxHeight` | Maximum occupied height. |
| `weightedBottom` | Sum of box volume × bottom height. |
| `weightedTop` | Sum of box volume × top height. |
| `weightedCenterHeight` | Sum of box volume × center height. |
| `weightedDistanceToOrigin` | Sum of box volume × (x + y + z) of the placement origin. |

All seven scores can be updated in constant time from the current state and a candidate placement. The weighted scores are volume-weighted, not mass-weighted.

### Beam-search evaluation and selection

The evaluation function determines which partial packings survive. `packedVolume` ranks them by current packed volume; `freeVolume` and `proportionalFreeVolume` also account for remaining box volume and a heuristic estimate of usable free volume. The experimental `maxEmptySpaceCapacity` and `disjointEmptySpaceCapacity` modes maintain maximal empty spaces (MES) and estimate capacity using the dimensions of a representative remaining box. The MES-based scores are exploratory and are not used in the recommended benchmark configuration.

The classical selection policy keeps the best *k* extensions in a bounded priority queue. The diversified policy retains a larger candidate pool (a configurable multiple of *k*) and selects candidates in quality order subject to a target pairwise Jaccard distance. Distance is defined on sets of exact placements (box identity, position and orientation). If too few candidates satisfy the threshold, the remaining slots are filled with the best rejected candidates.

The implementation evaluates lightweight extensions before constructing children. It computes pairwise intersections between parent packings once per diversified selection, then calculates distances between extensions in constant time. Only selected child states are materialized; the final child of each retained parent can reuse the parent's state via move semantics.

### CLI examples

```bash
# First-fit baseline
./build/release/packing_solver instances/tiny.json \
    greedyNaive results/naive.json

# Classical beam search: strategy, width, score, evaluation
./build/release/packing_solver instances/medium.json \
    beamSearch results/beam.json Combined 5 weightedCenterHeight packedVolume

# Diversified beam: additional pool multiplier and target minimum distance
./build/release/packing_solver instances/medium.json \
    beamSearch results/diverse.json Combined 20 weightedCenterHeight packedVolume 5 0.01

# Compare the algorithms and selected parameter configurations
./build/release/packing_solver instances/medium.json compare
```

The optional beam selection parameters must be supplied together. The width and pool multiplier must be positive integers, and the distance must be in [0, 1]; zero disables diversification.

## Experimental results

The repository includes historical benchmark CSVs and a deterministic generator for 90 synthetic instances (six families: uniform, homogeneous, heterogeneous, elongated, flat and perfect; three sizes: 50, 200 and 1,000 boxes; five seeds each). Perfect instances are generated by recursively splitting a container, so a complete packing exists by construction.

### Collision-detection performance

Profiling identified collision checks as a major bottleneck. Linear scans were replaced by a dynamic AABB tree with greedy insertion based on surface-area enlargement, followed by height-based tree rotations. Historical aggregate solver runtimes for 390 runs per size (13 configurations per instance):

| Boxes per instance | Linear scan | AABB tree | Balanced AABB tree | Speedup vs. linear |
|---:|---:|---:|---:|---:|
| 50 | 0.083 s | 0.085 s | 0.084 s | 0.98× |
| 200 | 3.606 s | 2.362 s | 2.182 s | 1.65× |
| 1,000 | 651.969 s | 166.825 s | 130.283 s | 5.00× |

All 1,170 packings were valid in each version. The packed-box counts, volume utilization and placement-attempt counts matched across the three versions. These are historical measurements; the balanced version includes additional search instrumentation, so the timings should be treated as indicative, not a controlled isolation of the effect of tree rotations.

Data: [linear scan](benchmarks/results_linear.csv), [AABB tree](benchmarks/results_AABB.csv), [balanced AABB tree](benchmarks/results.csv).

### Greedy vs. beam search

The diversification experiment compares 18 beam configurations and two greedy baselines on the same 30 instances of 200 boxes. All 600 runs produced valid packings. Selected configurations using `weightedCenterHeight`, `Combined` and (for beam search) `packedVolume`:

| Configuration | Mean volume utilization | Mean solver runtime |
|---|---:|---:|
| `greedyNaive` (adjacent points) | 82.334% | 2.51 ms |
| Scored greedy | 85.313% | 6.90 ms |
| Classical beam, width 5 | 85.445% | 31.94 ms |
| Classical beam, width 20 | 85.349% | 123.54 ms |
| Diversified beam, width 20, pool ×5, distance 0.01 | **85.850%** | 145.74 ms |

The best tested diversified configuration improved mean utilization by 0.501 percentage points over the classical beam of the same width, at approximately 1.18× its runtime. However, the scored greedy heuristic remains a strong baseline: the same diversified configuration was about 21× slower than greedy for a 0.537-point gain. Increasing beam width or diversification strength does not consistently improve solution quality. These results are specific to this synthetic instance set and parameter sweep; they are not claims about general performance or unseen instances.

Data: [diversification experiment](benchmarks/results_diversity.csv). Other historical experiments on [geometric scores](benchmarks/results_geometric_scores.csv), [evaluation functions](benchmarks/results_evaluation_functions.csv) and [MES-based evaluations](benchmarks/results_mes.csv) are retained for comparison. The archived MES experiment used a representative-box count in a volume-based score; these historical results should not be used to assess a volume-consistent MES evaluation.

## Reproducing benchmarks

Generate the instances (generated files are not tracked by Git):

```bash
python3 benchmarks/generate_instances.py
```

Reproduce the 600-run diversification experiment:

```bash
python3 benchmarks/run_benchmarks.py \
    --sizes 200 --strategies Combined --beam-widths 5 20 \
    --scores weightedCenterHeight --evaluations packedVolume \
    --pool-multipliers 5 20 --min-distances 0.01 0.02 0.05 0.10 \
    --output benchmarks/results_diversity_new.csv

python3 benchmarks/analyze_results.py \
    --input benchmarks/results_diversity_new.csv \
    --output-dir benchmarks/diversity_analysis
```

The classical configuration is included automatically. `--families`, `--sizes`, `--seeds`, `--strategies`, `--scores`, `--evaluations` and `--beam-only` allow smaller or targeted experiments. See `--help` for the full options. Use an explicit output filename to avoid overwriting the historical `benchmarks/results.csv`.

Benchmark mode for an individual run writes metrics rather than placements:

```bash
./build/release/packing_solver benchmark instances/medium.json \
    beamSearch results/metrics.json Combined 20 weightedCenterHeight packedVolume 5 0.01
```

Reported runtime excludes instance loading, sorting and subsequent packing validation. Metrics include utilization, packed/unpacked counts, validity, extreme-point counts, placement attempts and AABB collision-query statistics. Additional MES and beam diversity diagnostics are available in the interactive `compare` mode; they are not currently exported by the JSON metrics writer. The optional pairwise diversity instrumentation is disabled in benchmark mode to avoid distorting runtime comparisons. CSV columns for unexported metrics may be empty.

## Project structure

```text
include/ and src/
├── algorithms/       # Greedy, beam search, scoring, evaluation, packing state
│   └── beam/          # Candidate extensions and selection policies
├── geometry/         # Box orientations, containment, AABB tree, empty spaces
├── metrics/          # Solution quality and search statistics
├── io/               # JSON input and output
└── Checker           # Independent packing validation
benchmarks/           # Instance generator, runner, analysis and historical CSVs
instances/            # Sample inputs
tests/               # GoogleTest tests and JSON fixtures
visualization/        # Matplotlib 3D viewer
```

The CMake build separates `packing_core` (geometry, heuristics and checker) from `packing_io` (JSON input/output). The independent checker uses pairwise overlap checks, containment, unique box IDs and valid orientations rather than relying on the search tree.

## Testing and next steps

The existing tests cover box geometry, rotations, placement feasibility, JSON input validation and AABB tree operations, including randomized comparisons with linear collision detection and copy/move semantics. Further work includes broader regression coverage for beam selection and empty-space maintenance, voluntary rejection of feasible placements, alternative box orderings, local search and physical packing constraints.

## Author

Pierre Hoppenot