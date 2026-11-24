#pragma once

#include "geometry/Box.hpp"

struct Container {
    double width;
    double height;
    double depth;
};

bool isInsideContainer(
    const Placement& placement,
    const Container& container
);

// Returns true if the new placement is consistent with the container and the already made placements
bool canPlace(const Placement& placement, const Container& container, const std::vector<Placement>& placements);