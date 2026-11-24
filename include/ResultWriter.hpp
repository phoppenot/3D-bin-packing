#pragma once

#include "geometry/Container.hpp"
#include <string>
#include <vector>

void writeResult(
    const std::string& filename,
    const Container& container,
    const std::vector<Placement>& placements
);