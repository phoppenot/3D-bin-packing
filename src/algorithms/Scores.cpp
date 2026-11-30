#include <algorithm>

#include "algorithms/Scores.hpp"


double scores::lowestPosition(const Placement &candidate, const PackingState&)
{
    return candidate.position.z;
}

double scores::lowestTop(const Placement &candidate, const PackingState&)
{
    return candidate.position.z + candidate.orientedBox.height;
}

double scores::closestToOrigin(const Placement &candidate, const PackingState&)
{
    return candidate.position.x + candidate.position.y + candidate.position.z;
}

double scores::smallestBoundingBox(const Placement& candidate, const PackingState& state)
{
    return
        std::max(state.boundingBox.width, candidate.position.x + candidate.orientedBox.width) *
        std::max(state.boundingBox.depth, candidate.position.y + candidate.orientedBox.depth) *
        std::max(state.boundingBox.height, candidate.position.z + candidate.orientedBox.height);
}

double geometricScores::boundingBoxVolume(const Placement &placement, const PackingState& state, double )
{
    return volume(expandedBoundingBox(state.boundingBox, placement));
}

double geometricScores::boundingBoxSurface(const Placement &placement, const PackingState& state, double)
{
    return surfaceArea(expandedBoundingBox(state.boundingBox, placement));
}

double geometricScores::maxHeight(const Placement &placement, const PackingState&, double parentScore)
{
    return std::max(parentScore, placement.position.z + placement.orientedBox.height);
}

double geometricScores::weightedTop(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.z + placement.orientedBox.height);
}

double geometricScores::weightedCenterHeight(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.z + placement.orientedBox.height / 2.0);
}

double geometricScores::weightedDistanceToOrigin(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.x + placement.position.y + placement.position.z);
}
