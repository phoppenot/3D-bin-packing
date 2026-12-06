import argparse
import csv
import json
import math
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
    "pool_multiplier",
    "min_distance",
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
    "average_selected_parents",
    "average_selected_children",
    "single_parent_ratio",
    "average_max_children_per_parent",
    "average_packing_distance",
    "average_min_packing_distance",
    "identical_pairs_ratio",
]


def run_solver(solver, instance, algorithm, strategy, beam_width, geometric_score, evaluation_function, pool_multiplier, min_distance, output):
    command = [
        str(solver.resolve()),
        "benchmark",
        str(instance),
        geometric_score if algorithm == "greedyExtremePoints" else algorithm,
        str(output),
    ]

    if strategy is not None:
        command.append(strategy)

    if algorithm == "beamSearch":
        command.extend([str(beam_width), geometric_score, evaluation_function])
        # Keep the original CLI for the classical configuration.
        if min_distance > 0:
            command.extend([str(pool_multiplier), str(min_distance)])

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

    parser.add_argument("--pool-multipliers", nargs="+", type=int, default=[5, 20],
                        help="Pool multipliers for diversified beam search.")
    parser.add_argument("--min-distances", nargs="+", type=float, default=[],
                        help="Positive target distances to test; omitted means classical only.")
    parser.add_argument("--seeds", nargs="+", type=int, default=list(range(5)),
                        help="Instance seeds (default: 0 1 2 3 4).")
    parser.add_argument("--solver", type=Path, default=SOLVER)
    parser.add_argument("--instances-dir", type=Path, default=INSTANCES_DIR)
    args = parser.parse_args()

    if any(p < 1 for p in args.pool_multipliers):
        parser.error("--pool-multipliers must be positive.")
    if any(not math.isfinite(d) or not 0 <= d <= 1 for d in args.min_distances):
        parser.error("--min-distances must be finite and in [0, 1].")
    if args.min_distances and not args.beam_widths:
        parser.error("--min-distances requires --beam-widths.")
    if any(seed < 0 for seed in args.seeds):
        parser.error("--seeds must be nonnegative.")
    for key in ("families", "sizes", "strategies", "beam_widths", "geometric_scores",
                "evaluation_functions", "pool_multipliers", "min_distances", "seeds"):
        setattr(args, key, list(dict.fromkeys(getattr(args, key))))

    # Always include one classical baseline; p=1 has no diversification effect.
    selection_configs = [(1, 0.0)] + [
        (p, d) for p in args.pool_multipliers for d in args.min_distances
        if p > 1 and d > 0
    ]

    if any(width <= 0 for width in args.beam_widths):
        parser.error("--beam-widths must contain strictly positive integers.")

    if args.beam_only and not args.beam_widths:
        parser.error("--beam-only requires --beam-widths.")

    configurations = []
    if not args.beam_only:
        configurations.append(("greedyNaive", None, 0, "-", "-", 0, 0.0))
        configurations.extend(
            ("greedyExtremePoints", strategy, 0, geometric_score, "-", 0, 0.0)
            for geometric_score in args.geometric_scores
            for strategy in args.strategies
        )

    configurations.extend(
        ("beamSearch", strategy, beam_width, geometric_score, evaluation_function, pool_multiplier, min_distance)
        for strategy in args.strategies
        for beam_width in args.beam_widths
        for geometric_score in args.geometric_scores
        for evaluation_function in args.evaluation_functions
        for pool_multiplier, min_distance in selection_configs
    )

    instances = [
        (family, size, seed, args.instances_dir / family / f"{family}_{size}_{seed}.json")
        for family in args.families for size in args.sizes for seed in args.seeds
    ]
    if not args.solver.is_file():
        parser.error(f"Solver not found: {args.solver}")
    missing = [str(path) for _, _, _, path in instances if not path.is_file()]
    if missing:
        parser.error(f"Missing {len(missing)} instances; first: {missing[0]}")
    total_runs = len(instances) * len(configurations)
    completed = 0
    print(f"Running {total_runs} configurations across all instances.", flush=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / "metrics.json"

        with args.output.open("w", newline="") as file:
            writer = csv.DictWriter(file, fieldnames=FIELDS)
            writer.writeheader()

            unknown_fields = set()
            for family, size, seed, instance in instances:
                for (algorithm, strategy, beam_width, geometric_score,
                     evaluation_function, pool_multiplier, min_distance) in configurations:
                    print(
                        f"[{completed + 1}/{total_runs}] {instance.stem}: "
                        f"{algorithm} {strategy or ''} {beam_width or ''} "
                        f"{geometric_score} {evaluation_function} "
                        f"p={pool_multiplier} d={min_distance}",
                        flush=True,
                    )
                    metrics = run_solver(
                        args.solver, instance, algorithm, strategy, beam_width,
                        geometric_score, evaluation_function, pool_multiplier,
                        min_distance, output,
                    )
                    required = {"runtime_ms", "packed_boxes", "unpacked_boxes",
                                "volume_utilization", "valid"}
                    if missing := required - metrics.keys():
                        raise ValueError(f"Missing metrics: {sorted(missing)}")
                    if metrics["valid"] is not True:
                        raise RuntimeError(f"Invalid packing: {instance.stem}, {algorithm}")
                    new_fields = set(metrics) - set(FIELDS) - unknown_fields
                    if new_fields:
                        print(f"WARNING: Unrecognized JSON metrics ignored: {sorted(new_fields)}", flush=True)
                        unknown_fields.update(new_fields)
                    writer.writerow({
                        **{key: value for key, value in metrics.items() if key in FIELDS},
                        "instance": instance.stem,
                        "family": family,
                        "size": size,
                        "seed": seed,
                        "algorithm": algorithm,
                        "strategy": strategy or "Adjacent",
                        "beam_width": beam_width,
                        "geometric_score": geometric_score,
                        "evaluation_function": evaluation_function,
                        "pool_multiplier": pool_multiplier,
                        "min_distance": min_distance,
                    })
                    file.flush()
                    completed += 1
    print(f"Saved {completed} runs to {args.output}")


if __name__ == "__main__":
    main()
