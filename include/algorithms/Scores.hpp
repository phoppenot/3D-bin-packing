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

using ScoreFunction = std::function<double (const Placement&, const PackingState&)>;

namespace scores {
    double lowestPosition(const Placement& candidate, const PackingState& state);
    double lowestTop(const Placement& candidate, const PackingState& state);
    double closestToOrigin(const Placement& candidate, const PackingState& state);
    double smallestBoundingBox(const Placement& candidate, const PackingState& state);
}

using GeometricScoreFunction = std::function<double(const Placement&, const PackingState&, double)>;

namespace geometricScores {
    double boundingBoxVolume(const Placement& placement, const PackingState& state, double parentScore);
    double boundingBoxSurface(const Placement& placement, const PackingState& state, double parentScore);
    double maxHeight(const Placement& placement, const PackingState& state, double parentScore);
    double weightedTop(const Placement& placement, const PackingState& state, double parentScore);
    double weightedCenterHeight(const Placement& placement, const PackingState& state, double parentScore);
    double weightedDistanceToOrigin(const Placement& placement, const PackingState& state, double parentScore);
}