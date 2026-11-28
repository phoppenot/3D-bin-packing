#pragma once

#include <string>
#include <vector>

#include "geometry/Container.hpp"
#include "evaluations/Metrics.hpp"

void writeResult(
    const std::string& filename,
    const Container& container,
    const std::vector<Placement>& placements
);

void writeMetrics(const std::string& filename, const PackingMetrics& metrics);