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
};

void applyPlacement(PartialPacking& partial, const Placement& placement, const Container& container, ExtremePointStrategy strategy);