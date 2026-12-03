#pragma once

#include "geometry/AABB.hpp"
#include "metrics/Metrics.hpp"


std::vector<AABB> splitEmptySpace(const AABB& space, const AABB& obstacle);

void updateEmptySpaces(std::vector<AABB>& emptySpaces, const AABB& placedBox, SearchStats* stats = nullptr);