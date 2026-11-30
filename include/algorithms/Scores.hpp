#pragma once

#include <functional>
#include <vector>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"


struct PackingState{
    const Container& container;
    const std::vector<Placement>& placements;
    const Container& boundingBox;
};

using ScoreFunction = std::function<double (const Placement&, const PackingState&, double)>;

namespace scores {
    double boundingBoxVolume(const Placement& placement, const PackingState& state, double parentScore);
    double boundingBoxSurface(const Placement& placement, const PackingState& state, double parentScore);
    double maxHeight(const Placement& placement, const PackingState& state, double parentScore);
    double weightedTop(const Placement& placement, const PackingState& state, double parentScore);
    double weightedCenterHeight(const Placement& placement, const PackingState& state, double parentScore);
    double weightedDistanceToOrigin(const Placement& placement, const PackingState& state, double parentScore);
    double weightedBottom(const Placement& placement, const PackingState&, double parentScore);
}