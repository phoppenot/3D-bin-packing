#include <algorithm>
#include <iterator>
#include <vector>
#include <ranges>

#include "geometry/EmptySpaces.hpp"
#include "algorithms/Evaluations.hpp"

std::vector<AABB> splitEmptySpace(const AABB& space, const AABB& obstacle)
{
    if (!intersects(space, obstacle))
        return {space};
    
    std::vector<AABB> newSpaces;
    newSpaces.reserve(6);
    
    // top space
    if (space.max.z > obstacle.max.z)
        newSpaces.push_back(AABB{Position{space.min.x, space.min.y, obstacle.max.z}, Position{space.max.x, space.max.y, space.max.z}});
    
    // bottom space
    if (space.min.z < obstacle.min.z)
        newSpaces.push_back(AABB{Position{space.min.x, space.min.y, space.min.z}, Position{space.max.x, space.max.y, obstacle.min.z}});

    // front space
    if (space.max.y > obstacle.max.y)
        newSpaces.push_back(AABB{Position{space.min.x, obstacle.max.y, space.min.z}, Position{space.max.x, space.max.y, space.max.z}});

    // back space
    if (space.min.y < obstacle.min.y)
        newSpaces.push_back(AABB{Position{space.min.x, space.min.y, space.min.z}, Position{space.max.x, obstacle.min.y, space.max.z}});

    // right space
    if (space.max.x > obstacle.max.x)
        newSpaces.push_back(AABB{Position{obstacle.max.x, space.min.y, space.min.z}, Position{space.max.x, space.max.y, space.max.z}});

    // left space
    if (space.min.x < obstacle.min.x)   
        newSpaces.push_back(AABB{Position{space.min.x, space.min.y, space.min.z}, Position{obstacle.min.x, space.max.y, space.max.z}});
    
    return newSpaces;
}

void updateEmptySpaces(std::vector<AABB>& emptySpaces, const AABB& placedBox, SearchStats* stats)
{
    auto firstIntersected = std::partition(emptySpaces.begin(), emptySpaces.end(),
        [&](const AABB& space) {
            return !intersects(space, placedBox);
        }
    );

    if (stats != nullptr)
        stats->recordEmptySpaceUpdate(std::distance(firstIntersected, emptySpaces.end()));


    // generate the new spaces by spliting the intersecting ones
    std::vector<AABB> newSpaces;
    newSpaces.reserve(std::distance(firstIntersected, emptySpaces.end()) * 6);

    for (const AABB& spaceTosplit : std::ranges::subrange(firstIntersected, emptySpaces.end())) {
        std::vector<AABB> split = splitEmptySpace(spaceTosplit, placedBox);
        newSpaces.insert(newSpaces.end(), split.begin(), split.end());
    }

    // removing the original intersecting spaces
    emptySpaces.erase(firstIntersected, emptySpaces.end());

    for (const AABB& space : newSpaces) {
        if (std::any_of(emptySpaces.begin(), emptySpaces.end(), 
                [&](const AABB& selected) {
                    return contains(selected, space);
                }
        ))
            continue;

        std::erase_if(emptySpaces, [&](const AABB& selected) {
            return contains(space, selected);
        });
        emptySpaces.push_back(space);
    }
}

std::vector<EmptySpaceCapacity> computeEmptySpaceCapacities(const std::vector<AABB>& emptySpaces, const std::vector<OrientedBox>& boxOrientations)
{
    std::vector<EmptySpaceCapacity> capacities;
    for (const AABB& emptySpace : emptySpaces) {
        const double capacity = estimatedCapacity(emptySpace, boxOrientations);
        if (capacity > 0)
            capacities.push_back(EmptySpaceCapacity{emptySpace, capacity});
    }

    std::sort(capacities.begin(), capacities.end(), [](const EmptySpaceCapacity& a, const EmptySpaceCapacity& b){return a.capacity > b.capacity;});

    return capacities;
}

double maxRemainingCapacity(const std::vector<EmptySpaceCapacity>& spaces, const AABB& candidate, const std::vector<OrientedBox>& boxOrientations)
{
    double bestCapacity = 0.0;

    for (const EmptySpaceCapacity& space : spaces) {
        if (space.capacity <= bestCapacity)
            return bestCapacity;
        
        if (!intersects(space.space, candidate))
            return space.capacity;
        
        for (const AABB& split : splitEmptySpace(space.space, candidate)) {
            bestCapacity = std::max(bestCapacity, estimatedCapacity(split, boxOrientations)); 
        }
    }
    return bestCapacity;
}

// spaces must be sorted by decreasing capacity
std::vector<EmptySpaceCapacity> selectDisjointEmptySpaces(const std::vector<EmptySpaceCapacity>& spaces)
{
    std::vector<EmptySpaceCapacity> selected;

    for (const EmptySpaceCapacity& space : spaces) {
        if (std::none_of(selected.begin(), selected.end(), [&](const EmptySpaceCapacity& sel){return intersects(sel.space, space.space);}))
            selected.push_back(space);
    }
    return selected;
}

double totalRemainingCapacity(const std::vector<EmptySpaceCapacity>& disjointSpaces, const AABB& candidate, const std::vector<OrientedBox>& boxOrientations)
{
    double totalCapacity = 0.0;

    for (const EmptySpaceCapacity& disjointSpace : disjointSpaces) {
        if (!intersects(disjointSpace.space, candidate)) {
            totalCapacity += disjointSpace.capacity;
            continue;
        }

        double bestCapacity = 0.0;
        for (const AABB& splitSpace : splitEmptySpace(disjointSpace.space, candidate)) {
            bestCapacity = std::max(bestCapacity, estimatedCapacity(splitSpace, boxOrientations));
        }
        totalCapacity += bestCapacity;
    }
    return totalCapacity;
}
