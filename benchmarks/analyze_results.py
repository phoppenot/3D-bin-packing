import pandas as pd
from pathlib import Path


RESULTS_FILE = Path(__file__).resolve().parent / "results.csv"

df = pd.read_csv(RESULTS_FILE)

summary = df.groupby(
    ["family", "size", "algorithm", "strategy"]
).agg(
    mean_utilization=("volume_utilization", "mean"),
    std_utilization=("volume_utilization", "std"),
    mean_runtime=("runtime_ms", "mean"),
    mean_packed_boxes=("packed_boxes", "mean"),
    mean_extreme_points=("average_extreme_points", "mean"),
    max_extreme_points=("max_extreme_points", "max"),
    mean_placement_attempts=("placement_attempts", "mean"),
    all_valid=("valid", "all"),
).reset_index()

summary["mean_utilization"] *= 100
summary["std_utilization"] *= 100

print(summary.to_string(index=False, float_format=lambda x: f"{x:.3f}"))