#pragma once

#include <cstddef>
#include <optional>

#include "geometry/Box.hpp"

struct Extension {
    std::size_t parentIndex;
    std::optional<Placement> placement;
    double packedVolume;
    double geometricScore;
    double evaluationScore;
};