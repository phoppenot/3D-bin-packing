#pragma once

#include <queue>
#include <vector>
#include <unordered_map>

#include "algorithms/beam/Extension.hpp"
#include "algorithms/PartialPacking.hpp"


struct BeamSelectionConfig {
    /// Candidate pool size multiplier when diversification is enabled.
    std::size_t poolMultiplier = 1;
    /// Target minimum Jaccard distance between selected extensions.
    /// Must be in [0, 1]. A value of 0 disables diversification.
    /// The threshold may be relaxed to fill the beam.
    double minDistance = 0.0;
};

bool isBetter(const Extension& a, const Extension& b);

using ExtensionQueue = std::priority_queue<Extension, std::vector<Extension>, decltype(&isBetter)>;

void considerExtension(ExtensionQueue& extensions, const Extension& candidate, std::size_t poolSize);

std::vector<Extension> selectExtensions(ExtensionQueue& extensions, const std::vector<PartialPacking>& beam, std::size_t beamWidth, const BeamSelectionConfig& selectionConfig, const std::unordered_map<int, std::size_t>& boxRanks);