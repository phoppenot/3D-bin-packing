#pragma once

#include "geometry/AABB.hpp"
#include "metrics/Metrics.hpp"


struct EmptySpaceCapacity {
    AABB space;
    double capacity;
};

std::vector<AABB> splitEmptySpace(const AABB& space, const AABB& obstacle);

void updateEmptySpaces(std::vector<AABB>& emptySpaces, const AABB& placedBox, SearchStats* stats = nullptr);

std::vector<EmptySpaceCapacity> computeEmptySpaceCapacities(const std::vector<AABB>& emptySpaces, const std::vector<OrientedBox>& boxOrientations);

double maxRemainingCapacity(const std::vector<EmptySpaceCapacity>& spaces, const AABB& candidate, const std::vector<OrientedBox>& boxOrientations);

std::vector<EmptySpaceCapacity> selectDisjointEmptySpaces(const std::vector<EmptySpaceCapacity>& spaces);

double totalRemainingCapacity(const std::vector<EmptySpaceCapacity>& disjointSpaces, const AABB& candidate, const std::vector<OrientedBox>& boxOrientations);