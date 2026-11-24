#include "geometry/Container.hpp"

bool isInsideContainer(const Placement &placement, const Container &container)
{
    OrientedBox box = placement.oriented_box;

    return 
        placement.position.x >= 0 && placement.position.x + placement.oriented_box.width <= container.width &&
        placement.position.y >= 0 && placement.position.y + placement.oriented_box.depth <= container.depth &&
        placement.position.z >= 0 && placement.position.z + placement.oriented_box.height <= container.height;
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