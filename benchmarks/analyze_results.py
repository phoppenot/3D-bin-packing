import argparse
import pandas as pd
from pathlib import Path


RESULTS_FILE = Path(__file__).resolve().parent / "results.csv"

parser = argparse.ArgumentParser()
parser.add_argument("--input", type=Path, default=RESULTS_FILE)
parser.add_argument("--beam-only", action="store_true", help="Analyze only beam search runs.")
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
    ["family", "size", "algorithm", "strategy", "beam_width", "geometric_score", "evaluation_function"]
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
).reset_index()

summary["mean_utilization"] *= 100
summary["std_utilization"] *= 100

def show(title, table):
    print(f"\n{title}")
    print(table.to_string(index=False, float_format=lambda x: f"{x:.3f}"))


columns = ["family", "size", "algorithm", "strategy", "beam_width", "geometric_score",
           "evaluation_function", "runs", "mean_utilization", "std_utilization", "mean_runtime", "all_valid"]
show("Per-family results (utilization in %, runtime in ms)", summary if args.details else summary[columns])

beam = df[df["algorithm"] == "beamSearch"].copy()
if not beam.empty:
    keys = ["family", "size", "seed", "strategy", "beam_width", "geometric_score"]
    if beam.duplicated(keys + ["evaluation_function"]).any():
        parser.error("Duplicate beam search configurations; paired comparisons require one run per configuration and seed.")

    baseline = beam.loc[beam["evaluation_function"] == "packedVolume", keys + ["volume_utilization", "runtime_ms"]].rename(
        columns={"volume_utilization": "baseline_utilization", "runtime_ms": "baseline_runtime"})
    paired = beam.merge(baseline, on=keys, how="inner", validate="many_to_one")
    if not paired.empty:
        paired["delta_pp"] = 100 * (paired["volume_utilization"] - paired["baseline_utilization"])
        paired["wins"] = paired["delta_pp"] > 1e-9
        paired["ties"] = paired["delta_pp"].abs() <= 1e-9
        paired["losses"] = paired["delta_pp"] < -1e-9

        def comparison(group_keys):
            result = paired.groupby(group_keys).agg(
                runs=("delta_pp", "size"),
                mean_utilization=("volume_utilization", "mean"),
                delta_pp=("delta_pp", "mean"),
                mean_runtime_ms=("runtime_ms", "mean"),
                baseline_runtime_ms=("baseline_runtime", "mean"),
                wins=("wins", "sum"), ties=("ties", "sum"), losses=("losses", "sum"),
                all_valid=("valid", "all"),
            ).reset_index()
            result["mean_utilization"] *= 100
            result["runtime_ratio"] = result["mean_runtime_ms"] / result["baseline_runtime_ms"].where(result["baseline_runtime_ms"] > 0)
            return result.drop(columns="baseline_runtime_ms")

        show("Paired comparison by family (all selected scores and widths)",
             comparison(["family", "size", "strategy", "evaluation_function"]))
        show("Paired comparison by score and width (all families)",
             comparison(["size", "strategy", "beam_width", "geometric_score", "evaluation_function"]))
        show("Overall paired comparison", comparison(["size", "strategy", "evaluation_function"]))
        if len(paired) != len(beam):
            print(f"WARNING: {len(beam) - len(paired)} runs have no matching packedVolume reference.")
    else:
        print("\nNo matching packedVolume reference for paired comparisons.")

