import argparse
import pandas as pd
from pathlib import Path


RESULTS_FILE = Path(__file__).resolve().parent / "results.csv"

parser = argparse.ArgumentParser()
parser.add_argument("--input", type=Path, default=RESULTS_FILE)
parser.add_argument("--beam-only", action="store_true", help="Analyze only beam search runs.")
parser.add_argument("--output-dir", type=Path, default=None, help="Optional directory for CSV summaries.")
parser.add_argument("--details", action="store_true", help="Print the full per-configuration metrics.")
args = parser.parse_args()

df = pd.read_csv(args.input)

# Earlier benchmarks stored the greedy score name in the algorithm column.
# Map the historical names to the corresponding unified geometric scores.
LEGACY_GREEDY_SCORES = {
    "lowestPosition": "weightedBottom",
    "lowestTop": "weightedTop",
    "closestToOrigin": "weightedDistanceToOrigin",
    "smallestBoundingBox": "boundingBoxVolume",
}
GEOMETRIC_SCORES = [
    "boundingBoxVolume", "boundingBoxSurface", "maxHeight", "weightedBottom",
    "weightedTop", "weightedCenterHeight", "weightedDistanceToOrigin",
]

if "beam_width" not in df.columns:
    df["beam_width"] = 0

if "geometric_score" not in df.columns:
    df["geometric_score"] = "-"
    # The first beam-search implementation used only boundingBoxVolume.
    df.loc[df["algorithm"] == "beamSearch", "geometric_score"] = "boundingBoxVolume"
else:
    df["geometric_score"] = df["geometric_score"].fillna("-")

# Also accept CSVs where the new score name is stored as the algorithm name.
score_names = {score: score for score in GEOMETRIC_SCORES}
score_names.update(LEGACY_GREEDY_SCORES)
legacy_greedy = df["algorithm"].isin(score_names)
df.loc[legacy_greedy, "geometric_score"] = df.loc[legacy_greedy, "algorithm"].map(score_names)
df.loc[legacy_greedy, "algorithm"] = "greedyExtremePoints"

# Historical beam-search runs used the lexicographic packed-volume criterion.
# Greedy algorithms do not use an evaluation function.
if "evaluation_function" not in df.columns:
    df["evaluation_function"] = "-"
    df.loc[df["algorithm"] == "beamSearch", "evaluation_function"] = "packedVolume"
else:
    df["evaluation_function"] = df["evaluation_function"].fillna("unknown")
    df.loc[df["algorithm"] != "beamSearch", "evaluation_function"] = "-"

# Old CSVs have only classical beam search.
beam_mask = df["algorithm"] == "beamSearch"
if "pool_multiplier" not in df:
    df["pool_multiplier"] = beam_mask.astype(int)
if "min_distance" not in df:
    df["min_distance"] = 0.0
for column in ("pool_multiplier", "min_distance"):
    df[column] = pd.to_numeric(df[column], errors="raise")
    if df[column].isna().any():
        parser.error(f"Missing values in {column}.")
if ((df["min_distance"] < 0) | (df["min_distance"] > 1)).any():
    parser.error("Invalid min_distance values.")

# Pre-AABB benchmark files do not contain tree metrics.
for column in (
    "tree_height", "average_leaf_depth", "collision_queries",
    "visited_nodes", "average_visited_nodes",
):
    if column not in df.columns:
        df[column] = float("nan")

if args.beam_only:
    df = df[df["algorithm"] == "beamSearch"].copy()

if df.empty:
    parser.error("No matching benchmark rows.")

# JSON booleans are written as True/False by csv.DictWriter.
valid = df["valid"].astype(str).str.strip().str.lower().map({"true": True, "false": False, "1": True, "0": False})
if valid.isna().any():
    parser.error("Invalid or missing values in the valid column.")
df["valid"] = valid.astype(bool)
if not df["valid"].all():
    parser.error("Invalid packings present; fix them before comparing results.")
for column in ("volume_utilization", "runtime_ms", "packed_boxes"):
    df[column] = pd.to_numeric(df[column], errors="raise")
    if df[column].isna().any():
        parser.error(f"Missing values in {column}.")
if not df["volume_utilization"].between(0, 1).all():
    parser.error("volume_utilization must be a fraction in [0, 1].")

DIVERSITY_COLUMNS = (
    "average_selected_parents", "average_selected_children", "single_parent_ratio",
    "average_max_children_per_parent", "average_packing_distance",
    "average_min_packing_distance", "identical_pairs_ratio",
)
for column in DIVERSITY_COLUMNS:
    if column not in df:
        df[column] = float("nan")
# The current benchmark CLI does not enable geometric diversity instrumentation.
# If zero-filled distance metrics are present, treat them as unavailable rather
# than claiming that the beam contains identical packings.
for column in ("average_packing_distance", "average_min_packing_distance", "identical_pairs_ratio"):
    df[column] = float("nan")

config_keys = ["algorithm", "strategy", "beam_width", "geometric_score",
               "evaluation_function", "pool_multiplier", "min_distance"]
instance_keys = ["family", "size", "seed"]
if df.duplicated(instance_keys + config_keys).any():
    parser.error("Duplicate instance/configuration rows.")


MES_COLUMNS = (
    "average_empty_spaces", "max_empty_spaces",
    "average_large_empty_spaces", "max_large_empty_spaces",
    "average_median_compatible_spaces", "max_median_compatible_spaces",
    "average_intersected_empty_spaces", "valid_candidates",
)
for column in MES_COLUMNS:
    if column not in df.columns:
        df[column] = float("nan")

df["valid_candidate_pct"] = 100 * df["valid_candidates"] / df["placement_attempts"].where(df["placement_attempts"] > 0)
# greedyNaive does not enumerate all valid candidates.
df.loc[df["algorithm"] == "greedyNaive", "valid_candidate_pct"] = float("nan")

summary = df.groupby(
    ["family", "size"] + config_keys
).agg(
    runs=("volume_utilization", "size"),
    mean_utilization=("volume_utilization", "mean"),
    std_utilization=("volume_utilization", "std"),
    mean_runtime=("runtime_ms", "mean"),
    mean_packed_boxes=("packed_boxes", "mean"),
    mean_extreme_points=("average_extreme_points", "mean"),
    max_extreme_points=("max_extreme_points", "max"),
    mean_placement_attempts=("placement_attempts", "mean"),
    all_valid=("valid", "all"),
    mean_tree_height=("tree_height", "mean"),
    max_tree_height=("tree_height", "max"),
    mean_leaf_depth=("average_leaf_depth", "mean"),
    mean_collision_queries=("collision_queries", "mean"),
    mean_total_visited_nodes=("visited_nodes", "mean"),
    mean_visited_nodes_per_query=("average_visited_nodes", "mean"),
    mean_empty_spaces=("average_empty_spaces", "mean"),
    max_empty_spaces=("max_empty_spaces", "max"),
    mean_large_empty_spaces=("average_large_empty_spaces", "mean"),
    max_large_empty_spaces=("max_large_empty_spaces", "max"),
    mean_compatible_spaces=("average_median_compatible_spaces", "mean"),
    max_compatible_spaces=("max_median_compatible_spaces", "max"),
    mean_intersected_spaces=("average_intersected_empty_spaces", "mean"),
    mean_valid_candidates=("valid_candidates", "mean"),
    mean_valid_candidate_pct=("valid_candidate_pct", "mean"),
    mean_selected_parents=("average_selected_parents", "mean"),
    mean_selected_children=("average_selected_children", "mean"),
    mean_single_parent_ratio=("single_parent_ratio", "mean"),
    mean_max_children_per_parent=("average_max_children_per_parent", "mean"),
).reset_index()

summary["mean_utilization"] *= 100
summary["std_utilization"] *= 100

def show(title, table):
    print(f"\n{title}")
    print(table.to_string(index=False, float_format=lambda x: f"{x:.3f}"))


def save(name, table):
    if args.output_dir is not None:
        args.output_dir.mkdir(parents=True, exist_ok=True)
        table.to_csv(args.output_dir / f"{name}.csv", index=False)

columns = ["family", "size"] + config_keys + [
    "runs", "mean_utilization", "std_utilization", "mean_runtime", "all_valid"]
show("Per-family results (utilization in %, runtime in ms)", summary if args.details else summary[columns])
save("per_family", summary)

# Count ties for every configuration attaining the best utilization on an
# instance. Only compare instances with the full grid of configurations for
# their size, so incomplete runs do not inflate victory counts.
counts = df[["size"] + config_keys].drop_duplicates().groupby("size").size()
actual = df.groupby(instance_keys)["algorithm"].transform("size")
complete = actual.eq(df["size"].map(counts))
if not complete.all():
    print(f"WARNING: excluding {(~complete).sum()} rows from overall ranking (incomplete configuration grid).")
full = df[complete].copy()
if not full.empty:
    best = full.groupby(instance_keys)["volume_utilization"].transform("max")
    full["best_or_tied"] = (best - full["volume_utilization"]).abs() <= 1e-11
    full["gap_to_best_pp"] = 100 * (best - full["volume_utilization"])
    overall = full.groupby(["size"] + config_keys).agg(
        runs=("volume_utilization", "size"),
        mean_utilization=("volume_utilization", "mean"),
        std_utilization=("volume_utilization", "std"),
        mean_runtime_ms=("runtime_ms", "mean"),
        median_runtime_ms=("runtime_ms", "median"),
        mean_packed_boxes=("packed_boxes", "mean"),
        best_or_tied=("best_or_tied", "sum"),
        mean_gap_to_best_pp=("gap_to_best_pp", "mean"),
    ).reset_index()
    overall[["mean_utilization", "std_utilization"]] *= 100
    overall = overall.sort_values(["size", "mean_utilization", "mean_runtime_ms"], ascending=[True, False, True])
    show("Overall ranking (all families; complete instances only)", overall)
    save("overall", overall)

beam = df[df["algorithm"] == "beamSearch"].copy()
if not beam.empty:
    # Compare each variant to the classical beam at the same width, score,
    # evaluation, strategy and instance (not to a different beam width).
    keys = instance_keys + ["strategy", "beam_width", "geometric_score", "evaluation_function"]
    baseline = beam.loc[beam["min_distance"].eq(0), keys + ["volume_utilization", "runtime_ms"]].rename(
        columns={"volume_utilization": "baseline_utilization", "runtime_ms": "baseline_runtime"})
    if baseline.duplicated(keys).any():
        parser.error("Multiple classical baselines for the same instance and settings.")
    variants = beam[beam["min_distance"] > 0]
    paired = variants.merge(baseline, on=keys, how="inner", validate="many_to_one")
    if len(paired) != len(variants):
        print(f"WARNING: {len(variants) - len(paired)} diversified runs have no matching classical reference.")
    if not paired.empty:
        paired["delta_pp"] = 100 * (paired["volume_utilization"] - paired["baseline_utilization"])
        paired["wins"] = paired["delta_pp"] > 1e-9
        paired["ties"] = paired["delta_pp"].abs() <= 1e-9
        paired["losses"] = paired["delta_pp"] < -1e-9

        def comparison(group_keys):
            result = paired.groupby(group_keys).agg(
                runs=("delta_pp", "size"),
                mean_utilization=("volume_utilization", "mean"),
                mean_delta_pp=("delta_pp", "mean"),
                std_delta_pp=("delta_pp", "std"),
                mean_runtime_ms=("runtime_ms", "mean"),
                baseline_runtime_ms=("baseline_runtime", "mean"),
                wins=("wins", "sum"), ties=("ties", "sum"), losses=("losses", "sum"),
            ).reset_index()
            result["mean_utilization"] *= 100
            result["runtime_ratio"] = result["mean_runtime_ms"] / result["baseline_runtime_ms"].where(result["baseline_runtime_ms"] > 0)
            return result.sort_values(["size", "beam_width", "mean_delta_pp"], ascending=[True, True, False])

        group_keys = ["size", "strategy", "beam_width", "geometric_score", "evaluation_function", "pool_multiplier", "min_distance"]
        per_family = comparison(["family"] + group_keys)
        overall_paired = comparison(group_keys)
        show("Paired comparison versus classical beam (all families; delta in percentage points)", overall_paired)
        if args.details:
            show("Paired comparison by family", per_family)
        save("paired_overall", overall_paired)
        save("paired_per_family", per_family)
        save("paired_instances", paired)
    else:
        print("\nNo diversified runs with matching classical baselines.")
