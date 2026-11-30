#pragma once

#include "geometry/Box.hpp"

class AABBTree;
struct SearchStats;

struct Container {
    double width;
    double depth;
    double height;
};

double volume(const Container& container);

bool isInsideContainer(const Placement& placement, const Container& container);

// Returns true if the new placement is consistent with the container and the already made placements
bool canPlace(const Placement& placement, const Container& container, const std::vector<Placement>& placements);

bool canPlace(const Placement& candidate, const Container& container, const AABBTree& tree, SearchStats* stats = nullptr);

Container expandedBoundingBox(const Container& boundingBox, const Placement& placement);