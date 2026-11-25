import json
import sys
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def draw_box(ax, position, dimensions, box_id, color):
    x, y, z = position
    width, depth, height = dimensions

    vertices = [
        [x, y, z],
        [x + width, y, z],
        [x + width, y + depth, z],
        [x, y + depth, z],
        [x, y, z + height],
        [x + width, y, z + height],
        [x + width, y + depth, z + height],
        [x, y + depth, z + height]
    ]

    faces = [
        [vertices[i] for i in [0, 1, 2, 3]],
        [vertices[i] for i in [4, 5, 6, 7]],
        [vertices[i] for i in [0, 1, 5, 4]],
        [vertices[i] for i in [2, 3, 7, 6]],
        [vertices[i] for i in [1, 2, 6, 5]],
        [vertices[i] for i in [0, 3, 7, 4]]
    ]

    collection = Poly3DCollection(
        faces,
        alpha=0.65,
        facecolor=color,
        edgecolor="black"
    )

    ax.add_collection3d(collection)

    ax.text(
        x + width / 2,
        y + depth / 2,
        z + height / 2,
        str(box_id),
        ha="center",
        va="center"
    )


def visualize(filename):
    with open(filename, "r") as file:
        data = json.load(file)

    container = data["container"]

    width = container["width"]
    depth = container["depth"]
    height = container["height"]

    fig = plt.figure()
    ax = fig.add_subplot(111, projection="3d")

    # Draw the container boundaries
    ax.set_xlim(0, width)
    ax.set_ylim(0, depth)
    ax.set_zlim(0, height)

    cmap = plt.colormaps["tab20"]

    for i, placement in enumerate(data["placements"]):
        box = placement["box"]
        position = placement["position"]

        color = cmap(i % 20)
        draw_box(
            ax,
            (position["x"], position["y"], position["z"]),
            (box["width"], box["depth"], box["height"]),
            box["id"],
            color
        )

    ax.set_xlabel("Width (X)")
    ax.set_ylabel("Depth (Y)")
    ax.set_zlabel("Height (Z)")

    ax.set_box_aspect((width, depth, height))
    ax.set_title("3D Bin Packing Result")

    plt.show()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python visualize.py <result.json>")
        sys.exit(1)

    visualize(sys.argv[1])