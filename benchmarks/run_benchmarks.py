import argparse
import csv
import json
import subprocess
import tempfile
from pathlib import Path


ROOT_DIR = Path(__file__).resolve().parent.parent
SOLVER = ROOT_DIR / "build" / "release" / "packing_solver"
INSTANCES_DIR = ROOT_DIR / "instances" / "benchmarks"
RESULTS_FILE = ROOT_DIR / "benchmarks" / "results.csv"

FAMILIES = [
    "uniform",
    "homogeneous",
    "heterogeneous",
    "elongated",
    "flat",
    "perfect",
]

ALGORITHMS = [
    "lowestPosition",
    "lowestTop",
    "closestToOrigin",
    "smallestBoundingBox",
]

STRATEGIES = [
    "Adjacent",
    "Projected",
    "Combined",
]

SIZES = [50, 200, 1000]

FIELDS = [
    "instance",
    "family",
    "size",
    "seed",
    "algorithm",
    "strategy",
    "runtime_ms",
    "packed_boxes",
    "unpacked_boxes",
    "volume_utilization",
    "average_extreme_points",
    "max_extreme_points",
    "placement_attempts",
    "valid",
    "tree_height",
    "average_leaf_depth",
    "collision_queries",
    "visited_nodes",
    "average_visited_nodes",
]


def run_solver(instance, algorithm, strategy, output):
    command = [
        str(SOLVER),
        "benchmark",
        str(instance),
        algorithm,
        str(output),
    ]

    if strategy is not None:
        command.append(strategy)

    subprocess.run(command, check=True)

    with output.open() as file:
        return json.load(file)


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "--families",
        nargs="+",
        choices=FAMILIES,
        default=FAMILIES,
    )

    parser.add_argument(
        "--sizes",
        nargs="+",
        type=int,
        choices=SIZES,
        default=SIZES,
    )

    args = parser.parse_args()

    configurations = [("greedyNaive", None)]

    configurations.extend(
        (algorithm, strategy)
        for algorithm in ALGORITHMS
        for strategy in STRATEGIES
    )

    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / "metrics.json"

        with RESULTS_FILE.open("w", newline="") as file:
            writer = csv.DictWriter(file, fieldnames=FIELDS)
            writer.writeheader()

            for family in args.families:
                for size in args.sizes:
                    for seed in range(5):

                        instance = (
                            INSTANCES_DIR
                            / family
                            / f"{family}_{size}_{seed}.json"
                        )

                        for algorithm, strategy in configurations:
                            print(
                                f"{instance.stem}: "
                                f"{algorithm} {strategy or ''}",
                                flush=True,
                            )

                            metrics = run_solver(
                                instance,
                                algorithm,
                                strategy,
                                output,
                            )

                            writer.writerow({
                                "instance": instance.stem,
                                "family": family,
                                "size": size,
                                "seed": seed,
                                "algorithm": algorithm,
                                "strategy": strategy or "Adjacent",
                                **metrics,
                            })

                            file.flush()


if __name__ == "__main__":
    main()