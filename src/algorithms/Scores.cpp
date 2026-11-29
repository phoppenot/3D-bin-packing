#include <algorithm>

#include "algorithms/Scores.hpp"


double scores::lowestPosition(const Placement &candidate, const PackingState &state)
{
    return candidate.position.z;
}

double scores::lowestTop(const Placement &candidate, const PackingState &state)
{
    return candidate.position.z + candidate.orientedBox.height;
}

double scores::closestToOrigin(const Placement &candidate, const PackingState &state)
{
    return candidate.position.x + candidate.position.y + candidate.position.z;
}

double scores::smallestBoundingBox(const Placement &candidate, const PackingState &state)
{
    return
        std::max(state.boundingBox.width, candidate.position.x + candidate.orientedBox.width) *
        std::max(state.boundingBox.depth, candidate.position.y + candidate.orientedBox.depth) *
        std::max(state.boundingBox.height, candidate.position.z + candidate.orientedBox.height);
}