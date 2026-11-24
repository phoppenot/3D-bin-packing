#include <algorithm>

#include "algorithms/GreedyNaive.hpp"


std::vector<Placement> greedyNaive(const Instance& instance)
{
    std::vector<Placement> placements;
    std::vector<Position> extremePoints = {{0, 0, 0}};

    std::vector<Box> boxes = instance.boxes;

    // Sorting the boxes by decreasing sizes
    std::sort(boxes.begin(), boxes.end(), [](const Box& a, const Box& b){return a.width * a.depth * a.height > b.width * b.depth * b.height;});

    bool placed;
    for (const auto& box : boxes) {
        placed = false;
        // going through all the orientations in no particular order
        for (const auto& oriented_box : orientations(box)) {
            // going through all the extreme points in no particular order
            for (size_t i = 0; i < extremePoints.size(); ++i) {
                const Position point = extremePoints[i];
                const Placement candidate = Placement{oriented_box, point};
                if (canPlace(candidate, instance.container, placements)) {
                    // place the box in the container
                    placements.push_back(candidate);
                    placed = true;

                    // remove the extreme point from the list
                    extremePoints.erase(extremePoints.begin() + i);

                    // add the new extreme points
                    extremePoints.push_back(Position{point.x + oriented_box.width, point.y, point.z});
                    extremePoints.push_back(Position{point.x, point.y + oriented_box.depth, point.z});
                    extremePoints.push_back(Position{point.x, point.y, point.z + oriented_box.height});

                    break;
                }
            }
            if (placed)
                break;
        }
    }

    return placements;
}