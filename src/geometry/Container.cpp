#include "geometry/Container.hpp"
#include "geometry/AABB.hpp"
#include "evaluations/Metrics.hpp"

double volume(const Container &container)
{
    return container.width * container.depth * container.height;
}

bool isInsideContainer(const Placement &placement, const Container &container)
{
    OrientedBox box = placement.orientedBox;

    return 
        placement.position.x >= 0 && placement.position.x + placement.orientedBox.width <= container.width &&
        placement.position.y >= 0 && placement.position.y + placement.orientedBox.depth <= container.depth &&
        placement.position.z >= 0 && placement.position.z + placement.orientedBox.height <= container.height;
}

bool canPlace(const Placement& placement, const Container& container, const std::vector<Placement>& placements)
{
    if (!isInsideContainer(placement, container))
        return false;

    for (const auto& existingPlacement : placements) {
        if (intersects(placement, existingPlacement))
            return false;
    }
    return true;
}

bool canPlace(const Placement& candidate, const Container& container, const AABBTree& tree, SearchStats* stats)
{
    if (stats != nullptr)
        stats->recordCanPlaceCall();

    return isInsideContainer(candidate, container) && !tree.hasCollision(toAABB(candidate), stats);
}

Container expandedBoundingBox(const Container& boundingBox, const Placement& placement)
{
    return Container{
        std::max(boundingBox.width, placement.position.x + placement.orientedBox.width),
        std::max(boundingBox.depth, placement.position.y + placement.orientedBox.depth),
        std::max(boundingBox.height, placement.position.z + placement.orientedBox.height)
    };
}
