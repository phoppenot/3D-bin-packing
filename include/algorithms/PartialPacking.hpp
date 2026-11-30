#pragma once

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"
#include "geometry/AABB.hpp"


enum class ExtremePointStrategy {
    Adjacent,
    Projected,
    Combined
};

struct PartialPacking {
    std::vector<Placement> placements;
    std::vector<Position> extremePoints = {{0, 0, 0}};
    Container boundingBox = {0, 0, 0};
    AABBTree tree;
    double packedVolume = 0.0;
    double geometricScore = 0.0;
};

template<typename Callback>
void forEachCandidate(const Box& box, const PartialPacking& partial, const Container& container, Callback&& callback, SearchStats* stats = nullptr)
{
    // Enumerate all feasible combinations of orientations and extreme points.
    for (const auto& oriented_box : orientations(box)) {
        for (const auto& point : partial.extremePoints) {
            const Placement candidate = Placement{oriented_box, point};

            if (canPlace(candidate, container, partial.tree, stats))
                callback(candidate);
        }
    }
}

void applyPlacement(PartialPacking& partial, const Placement& placement, const Container& container, ExtremePointStrategy strategy);