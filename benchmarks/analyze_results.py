import argparse
import pandas as pd
from pathlib import Path


RESULTS_FILE = Path(__file__).resolve().parent / "results.csv"

parser = argparse.ArgumentParser()
parser.add_argument("--input", type=Path, default=RESULTS_FILE)
args = parser.parse_args()

df = pd.read_csv(args.input)

# Older benchmark files contain only greedy algorithms.
if "beam_width" not in df.columns:
    df["beam_width"] = 0

# Earlier beam search benchmarks used boundingBoxVolume exclusively.
if "geometric_score" not in df.columns:
    df["geometric_score"] = "-"
    df.loc[df["algorithm"] == "beamSearch", "geometric_score"] = "boundingBoxVolume"
else:
    df["geometric_score"] = df["geometric_score"].fillna("-")

# Pre-AABB benchmark files do not contain tree metrics.
for column in (
    "tree_height", "average_leaf_depth", "collision_queries",
    "visited_nodes", "average_visited_nodes",
):
    if column not in df.columns:
        df[column] = float("nan")

summary = df.groupby(
    ["family", "size", "algorithm", "strategy", "beam_width", "geometric_score"]
).agg(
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
).reset_index()

summary["mean_utilization"] *= 100
summary["std_utilization"] *= 100

print(summary.to_string(index=False, float_format=lambda x: f"{x:.3f}"))