#include <algorithm>

#include "algorithms/Scores.hpp"


double scores::boundingBoxVolume(const Placement &placement, const PackingState& state, double )
{
    return volume(expandedBoundingBox(state.boundingBox, placement));
}

double scores::boundingBoxSurface(const Placement &placement, const PackingState& state, double)
{
    return surfaceArea(expandedBoundingBox(state.boundingBox, placement));
}

double scores::maxHeight(const Placement &placement, const PackingState&, double parentScore)
{
    return std::max(parentScore, placement.position.z + placement.orientedBox.height);
}

double scores::weightedTop(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.z + placement.orientedBox.height);
}

double scores::weightedCenterHeight(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.z + placement.orientedBox.height / 2.0);
}

double scores::weightedDistanceToOrigin(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * (placement.position.x + placement.position.y + placement.position.z);
}

double scores::weightedBottom(const Placement& placement, const PackingState&, double parentScore)
{
    return parentScore + volume(placement.orientedBox) * placement.position.z;
}