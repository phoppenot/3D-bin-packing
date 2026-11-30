#pragma once

#include "geometry/Box.hpp"

class AABBTree;
struct SearchStats;

struct Container {
    double width;
    double depth;
    double height;
};

inline double volume(const Container &container)
{
    return container.width * container.depth * container.height;
}

inline double surfaceArea(const Container& container)
{
    return 2.0 * (container.width * container.depth
                + container.width * container.height
                + container.depth * container.height);
}

bool isInsideContainer(const Placement& placement, const Container& container);

// Returns true if the new placement is consistent with the container and the already made placements
bool canPlace(const Placement& placement, const Container& container, const std::vector<Placement>& placements);

bool canPlace(const Placement& candidate, const Container& container, const AABBTree& tree, SearchStats* stats = nullptr);

Container expandedBoundingBox(const Container& boundingBox, const Placement& placement);