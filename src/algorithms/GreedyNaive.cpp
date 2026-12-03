#include <algorithm>
#include <array>

#include "algorithms/GreedyNaive.hpp"
#include "geometry/AABB.hpp"


std::vector<Placement> greedyNaive(const Instance& instance, SearchStats* stats)
{
    std::vector<Placement> packing;
    AABBTree tree;
    std::vector<Position> extremePoints = {{0, 0, 0}};

    std::vector<Box> boxes = instance.boxes;

    bool placed;
    for (const auto& box : boxes) {
        // performance check
        if (stats != nullptr)
            stats->recordSearchState(extremePoints.size(), 0, 0, 0);

        placed = false;
        // going through all the orientations in no particular order
        for (const auto& oriented_box : orientations(box)) {
            // going through all the extreme points in no particular order
            for (size_t i = 0; i < extremePoints.size(); ++i) {
                const Position point = extremePoints[i];
                const Placement candidate = Placement{oriented_box, point};
                
                if (canPlace(candidate, instance.container, tree, stats)) {
                    // place the box in the container
                    packing.push_back(candidate);
                    // and in the tree
                    tree.insert(toAABB(candidate));
                    placed = true;

                    // remove the extreme point from the list
                    extremePoints.erase(extremePoints.begin() + i);


                    // addition of the new extreme points
                    std::array<Position, 3> newPoints = {   Position{point.x + oriented_box.width, point.y, point.z},
                                                            Position{point.x, point.y + oriented_box.depth, point.z},
                                                            Position{point.x, point.y, point.z + oriented_box.height}};
                    for (const auto& newPoint : newPoints) {
                        // Check container boundaries
                        if (newPoint.x >= instance.container.width ||
                            newPoint.y >= instance.container.depth ||
                            newPoint.z >= instance.container.height)
                            continue;

                        // Check for duplicates
                        if (std::find(extremePoints.begin(), extremePoints.end(), newPoint) != extremePoints.end())
                            continue;
                        
                        // Check whether the point is already occupied
                        if (std::any_of(packing.begin(), packing.end(),
                            [&newPoint](const Placement& placement) {return isInside(newPoint, placement);}))
                            continue;

                        extremePoints.push_back(newPoint);
                    }
                    break;
                }
            }
            if (placed)
                break;
        }
    }

    if (stats != nullptr) {
        stats->treeHeight = tree.height();
        stats->averageLeafDepth = tree.averageLeafDepth();
    }

    return packing;
}