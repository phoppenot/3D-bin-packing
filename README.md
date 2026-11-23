# 3D Bin Packing Solver

A C++ implementation of algorithms for the three-dimensional bin packing problem.

This project explores geometric algorithms and optimization heuristics for packing rectangular boxes into a three-dimensional container while respecting geometric constraints.

**Status:** Work in progress.

## Problem Description

Given a set of rectangular boxes and a container, the objective is to place as many boxes as possible inside the container while satisfying geometric constraints.

Each box is characterized by its width, height and depth. Boxes may be rotated, provided that their orientation is compatible with the allowed rotations.

The solver aims to:
- Maximize the total volume of packed boxes.
- Avoid overlaps between boxes.
- Ensure that all boxes remain inside the container.
- Explore different placement strategies and heuristics.

Additional constraints, such as stability and weight limits, may be considered in future extensions.

## Implemented Algorithms

This section will be updated as the project progresses.

| Algorithm | Description | Status |
|---|---|---|
| Greedy placement | Places boxes sequentially according to a heuristic ordering | Planned |
| Extreme Points | Generates candidate positions from the geometry of already placed boxes | Planned |
| Local search | Attempts to improve an existing packing solution | Planned |

## Technical Features

- 3D geometric representation of boxes and containers.
- Collision detection and containment checks.
- Orthogonal rotations of rectangular boxes.
- Heuristic-based placement strategies.
- Performance and solution-quality benchmarks.

## Project Structure

```text
3d-packing/
├── CMakeLists.txt
├── include/
│   ├── geometry/
│   ├── algorithms/
│   └── utils/
├── src/
│   ├── geometry/
│   ├── algorithms/
│   └── main.cpp
├── tests/
├── instances/
└── benchmarks/
```

## Requirements

- C++20 compatible compiler
- CMake 3.20 or later

## Build

```bash
git clone <repository-url>
cd 3d-packing

cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/packing_solver
```

The solver's input format and command-line options will be documented here as they are implemented.

## Testing

Tests cover the main geometric operations, including:
- Box containment.
- Intersection detection.
- Box rotations.
- Placement validity.

Run the tests with:

```bash
cd build
ctest --output-on-failure
```

## Benchmarks

The algorithms will be evaluated using several metrics:

- **Volume utilization:** ratio between the total volume of packed boxes and the container volume.
- **Number of packed boxes:** number of successfully placed boxes.
- **Execution time:** time required to compute a packing solution.

Benchmark instances will include different box sizes and instance characteristics.

## Future Work

- Implement and compare different placement heuristics.
- Improve candidate-position generation.
- Introduce stability constraints.
- Explore local search strategies.
- Add 3D visualization of packing solutions.
- Evaluate algorithm performance on benchmark instances.

## Author

Pierre Hoppenot
