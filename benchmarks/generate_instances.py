import random
import math
import json
from pathlib import Path


FAMILIES = [
    "uniform",
    "homogeneous",
    "heterogeneous",
    "elongated",
    "flat",
    "perfect",
]

SIZES = [50, 200, 1000]
SEEDS = range(5)
LOAD_FACTOR = 1.15

OUTPUT_DIR = Path(__file__).resolve().parent.parent / "instances" / "benchmarks"


def generate_perfect_instance(size, seed):
    rng = random.Random(seed)

    side = math.ceil(15 * size ** (1 / 3))

    blocks = [(side, side, side)]

    while len(blocks) < size:
        # Select a block with probability proportional to its volume.
        weights = [
            w * d * h if max(w, d, h) > 1 else 0
            for w, d, h in blocks
        ]

        index = rng.choices(
            range(len(blocks)),
            weights=weights,
            k=1,
        )[0]

        dimensions = list(blocks.pop(index))

        # Select an axis along which the block can be split.
        axes = [i for i in range(3) if dimensions[i] > 1]
        axis = rng.choice(axes)

        cut = rng.randint(1, dimensions[axis] - 1)

        first = dimensions.copy()
        second = dimensions.copy()

        first[axis] = cut
        second[axis] -= cut

        blocks.append(tuple(first))
        blocks.append(tuple(second))

    # Hide the original construction order.
    rng.shuffle(blocks)

    boxes = []

    for box_id, block in enumerate(blocks):
        dimensions = list(block)
        rng.shuffle(dimensions)

        width, depth, height = dimensions

        boxes.append({
            "id": box_id,
            "width": width,
            "depth": depth,
            "height": height,
            "weight": rng.randint(1, 30),
        })

    return {
        "container": {
            "width": side,
            "depth": side,
            "height": side,
        },
        "boxes": boxes,
    }

def generate_dimensions(family, rng):
    match family:
        case "uniform":
            dimensions = [rng.randint(5, 25) for _ in range(3)]

        case "homogeneous":
            dimensions = [rng.randint(13, 17) for _ in range(3)]

        case "heterogeneous":
            low, high = rng.choice([(5, 10), (20, 30)])
            dimensions = [rng.randint(low, high) for _ in range(3)]

        case "elongated":
            dimensions = [
                rng.randint(30, 50),
                rng.randint(5, 10),
                rng.randint(5, 10),
            ]

        case "flat":
            dimensions = [
                rng.randint(2, 5),
                rng.randint(20, 35),
                rng.randint(20, 35),
            ]

        case _:
            raise ValueError(f"Unknown family: {family}")

    rng.shuffle(dimensions)
    return dimensions


def generate_instance(family, size, seed):

    if family == "perfect":
        return generate_perfect_instance(size, seed)

    rng = random.Random(seed)

    boxes = []
    total_volume = 0

    for box_id in range(size):
        width, depth, height = generate_dimensions(family, rng)

        boxes.append({
            "id": box_id,
            "width": width,
            "depth": depth,
            "height": height,
            "weight": rng.randint(1, 30),
        })

        total_volume += width * depth * height

    side = math.ceil((total_volume / LOAD_FACTOR) ** (1 / 3))

    # Ensure that every box individually fits in the container.
    side = max(
        side,
        max(
            max(box["width"], box["depth"], box["height"])
            for box in boxes
        ),
    )

    return {
        "container": {
            "width": side,
            "depth": side,
            "height": side,
        },
        "boxes": boxes,
    }


def main():
    for family in FAMILIES:
        directory = OUTPUT_DIR / family
        directory.mkdir(parents=True, exist_ok=True)

        for size in SIZES:
            for seed in SEEDS:
                instance = generate_instance(family, size, seed)

                filename = directory / f"{family}_{size}_{seed}.json"

                with filename.open("w") as file:
                    json.dump(instance, file, indent=2)


if __name__ == "__main__":
    main()
