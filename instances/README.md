# 3D Bin Packing — Test Instances

These JSON files are sample input instances for the 3D bin-packing project.

## JSON format

Each file contains:
- `container`: the container dimensions (`width`, `depth`, `height`);
- `boxes`: a list of boxes, each with `id`, `width`, `depth`, `height`, and `weight`.

All dimensions and weights are positive numbers. The instances use the axis convention:
- `width` along x,
- `depth` along y,
- `height` along z.

The files do not prescribe placements or orientations. A solver may choose among the allowed orthogonal rotations.

## Instances

| File | Purpose |
|---|---|
| `tiny.json` | Very small instance for checking the reader and basic solver behavior. |
| `small.json` | Small mixed-size instance for debugging greedy placement. |
| `medium.json` | More varied instance for comparing heuristics. |
| `many_small_boxes.json` | More items, useful for observing runtime and placement order. |
| `rotation_challenge.json` | Elongated boxes and dimensions chosen to make rotations relevant. |
| `over_capacity.json` | Deliberately difficult: contains more volume than the container can hold, and one box is individually too large in one dimension. |

## Notes

These are synthetic instances, not benchmark instances from a published dataset.
`over_capacity.json` is intentionally infeasible as a complete packing instance; a solver should place as many boxes as it can and report the unplaced ones, or clearly report infeasibility if that is how its interface is designed.

The JSON schema is deliberately simple and matches the project's current `Container` and `Box` fields. If your reader uses different key names, adjust either the reader or these files consistently.
