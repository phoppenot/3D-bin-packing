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

STRATEGIES = [
    "Adjacent",
    "Projected",
    "Combined",
]

GEOMETRIC_SCORES = [
    "boundingBoxVolume",
    "boundingBoxSurface",
    "maxHeight",
    "weightedBottom",
    "weightedTop",
    "weightedCenterHeight",
    "weightedDistanceToOrigin",
]

EVALUATION_FUNCTIONS = [
    "packedVolume",
    "freeVolume",
    "proportionalFreeVolume",
    "maxEmptySpaceCapacity",
    "disjointEmptySpaceCapacity",
]

SIZES = [50, 200, 1000]

FIELDS = [
    "instance",
    "family",
    "size",
    "seed",
    "algorithm",
    "strategy",
    "beam_width",
    "geometric_score",
    "evaluation_function",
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
    "average_empty_spaces",
    "max_empty_spaces",
    "average_large_empty_spaces",
    "max_large_empty_spaces",
    "average_median_compatible_spaces",
    "max_median_compatible_spaces",
    "average_intersected_empty_spaces",
    "valid_candidates",
]


def run_solver(instance, algorithm, strategy, beam_width, geometric_score, evaluation_function, output):
    command = [
        str(SOLVER),
        "benchmark",
        str(instance),
        geometric_score if algorithm == "greedyExtremePoints" else algorithm,
        str(output),
    ]

    if strategy is not None:
        command.append(strategy)

    if algorithm == "beamSearch":
        command.extend([str(beam_width), geometric_score, evaluation_function])

    output.unlink(missing_ok=True)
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

    parser.add_argument(
        "--strategies",
        nargs="+",
        choices=STRATEGIES,
        default=STRATEGIES,
    )

    parser.add_argument(
        "--beam-widths",
        nargs="+",
        type=int,
        default=[],
        help="Beam search widths to test (no beam search by default).",
    )

    parser.add_argument(
        "--geometric-scores", "--scores",
        nargs="+",
        choices=GEOMETRIC_SCORES,
        default=GEOMETRIC_SCORES,
        help="Geometric scores to test for greedy extreme points and beam search (all by default).",
    )

    parser.add_argument(
        "--evaluation-functions", "--evaluations",
        nargs="+",
        choices=EVALUATION_FUNCTIONS,
        default=["packedVolume", "freeVolume", "proportionalFreeVolume"],
        help="Evaluation functions for beam search (the three original evaluations by default).",
    )

    parser.add_argument(
        "--output",
        type=Path,
        default=RESULTS_FILE,
        help="Output CSV file (overwritten if it already exists).",
    )

    parser.add_argument(
        "--beam-only",
        action="store_true",
        help="Skip the greedy algorithms (requires --beam-widths).",
    )

    args = parser.parse_args()

    if any(width <= 0 for width in args.beam_widths):
        parser.error("--beam-widths must contain strictly positive integers.")

    if args.beam_only and not args.beam_widths:
        parser.error("--beam-only requires --beam-widths.")

    configurations = []
    if not args.beam_only:
        configurations.append(("greedyNaive", None, 0, "-", "-"))
        configurations.extend(
            ("greedyExtremePoints", strategy, 0, geometric_score, "-")
            for geometric_score in args.geometric_scores
            for strategy in args.strategies
        )

    configurations.extend(
        ("beamSearch", strategy, beam_width, geometric_score, evaluation_function)
        for strategy in args.strategies
        for beam_width in args.beam_widths
        for geometric_score in args.geometric_scores
        for evaluation_function in args.evaluation_functions
    )

    total_runs = len(args.families) * len(args.sizes) * 5 * len(configurations)
    completed = 0
    print(f"Running {total_runs} configurations across all instances.", flush=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / "metrics.json"

        with args.output.open("w", newline="") as file:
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

                        for algorithm, strategy, beam_width, geometric_score, evaluation_function in configurations:
                            print(
                                f"[{completed + 1}/{total_runs}] {instance.stem}: "
                                f"{algorithm} {strategy or ''}"
                                f"{' ' + str(beam_width) if beam_width else ''}"
                                f"{' ' + geometric_score if geometric_score != '-' else ''}"
                                f"{' ' + evaluation_function if evaluation_function != '-' else ''}",
                                flush=True,
                            )

                            metrics = run_solver(
                                instance,
                                algorithm,
                                strategy,
                                beam_width,
                                geometric_score,
                                evaluation_function,
                                output,
                            )

                            writer.writerow({
                                "instance": instance.stem,
                                "family": family,
                                "size": size,
                                "seed": seed,
                                "algorithm": algorithm,
                                "strategy": strategy or "Adjacent",
                                "beam_width": beam_width,
                                "geometric_score": geometric_score,
                                "evaluation_function": evaluation_function,
                                **metrics,
                            })

                            file.flush()
                            completed += 1


if __name__ == "__main__":
    main()
