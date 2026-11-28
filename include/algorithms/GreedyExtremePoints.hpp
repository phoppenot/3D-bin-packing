#pragma once

#include <functional>
#include<vector>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"
#include "Instance.hpp"
#include "evaluations/Metrics.hpp"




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

enum class ExtremePointStrategy {
    Adjacent,
    Projected,
    Combined
};

//
std::vector<Placement> greedyExtremePoints(const Instance& instance, const ScoreFunction& scoreFunction, ExtremePointStrategy strategy, SearchStats* stats = nullptr);