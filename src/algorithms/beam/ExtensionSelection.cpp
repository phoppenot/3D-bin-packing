
#include "algorithms/beam/ExtensionSelection.hpp"

#include <algorithm>


namespace {
    std::vector<std::vector<std::size_t>> computeParentIntersections(const std::vector<PartialPacking>& beam, const std::unordered_map<int, std::size_t>& boxRanks)
    {
        std::vector<std::vector<std::size_t>> matrix(beam.size(), std::vector<std::size_t>(beam.size()));

        for (std::size_t i = 0; i < beam.size(); ++i) {
            matrix[i][i] = beam[i].placements.size();
            for (std::size_t j = i + 1; j < beam.size(); ++j) {
                const std::size_t intersectionSize = packingIntersectionSize(beam[i].placements, beam[j].placements, boxRanks);
                matrix[i][j] = intersectionSize;
                matrix[j][i] = intersectionSize;
            }
        }
        return matrix;
    }

    double extensionDistance(const Extension& a, const Extension& b, const std::vector<std::vector<std::size_t>>& parentIntersections)
    {
        std::size_t intersectionSize = parentIntersections[a.parentIndex][b.parentIndex] + (a.placement && a.placement == b.placement ? 1 : 0);
        std::size_t sizeA = parentIntersections[a.parentIndex][a.parentIndex] + a.placement.has_value();
        std::size_t sizeB = parentIntersections[b.parentIndex][b.parentIndex] + b.placement.has_value();

        if (sizeA == 0 && sizeB == 0)
            return 0.0;

        return 1.0 - static_cast<double>(intersectionSize) / (sizeA + sizeB - intersectionSize);
    }

    std::vector<Extension> selectDiverseExtensions(const std::vector<Extension>& candidates, std::size_t beamWidth, double minDistance, const std::vector<std::vector<std::size_t>>& parentIntersections)
    {
        std::vector<Extension> selected;
        selected.reserve(beamWidth);

        std::vector<std::size_t> rejectedIndices;

        for (std::size_t i = 0; i < candidates.size() && selected.size() < beamWidth; ++i) {
            if (std::all_of(selected.begin(), selected.end(), [&](const Extension& elem) {
                return minDistance <= extensionDistance(elem, candidates[i], parentIntersections);})
            )
                selected.push_back(candidates[i]);
            
            else
                rejectedIndices.push_back(i);

        }

        std::size_t j = 0;
        while (selected.size() < beamWidth && j < rejectedIndices.size()) {
            selected.push_back(candidates[rejectedIndices[j++]]);
        }

        // sort by increasing evaluation score
        std::sort(selected.begin(), selected.end(), [](const Extension& a, const Extension& b) {return isBetter(b, a);});
        return selected;
    }
}


bool isBetter(const Extension& a, const Extension& b)
{
    if (a.evaluationScore != b.evaluationScore)
        return a.evaluationScore > b.evaluationScore;

    return a.geometricScore < b.geometricScore;
}

void considerExtension(ExtensionQueue& extensions, const Extension& candidate, std::size_t poolSize)
{
    // room for another candidate
    if (extensions.size() < poolSize) {
        extensions.push(candidate);
        return;
    }

    // unworthy candidate
    if (!isBetter(candidate, extensions.top()))
        return;

    // worthy candidate
    extensions.pop();
    extensions.push(candidate);
}

std::vector<Extension> selectExtensions(ExtensionQueue& extensions, const std::vector<PartialPacking>& beam, std::size_t beamWidth, const BeamSelectionConfig& selectionConfig, const std::unordered_map<int, std::size_t>& boxRanks)
{
    std::vector<Extension> candidatePool;
    candidatePool.reserve(extensions.size());

    while (!extensions.empty()) {
        candidatePool.push_back(extensions.top());
        extensions.pop();
    }

    std::vector<Extension> selectedExtensions;

    if (selectionConfig.minDistance > 0.0) {
        std::reverse(candidatePool.begin(), candidatePool.end());

        const auto parentIntersections = computeParentIntersections(beam, boxRanks);

        selectedExtensions = selectDiverseExtensions(candidatePool, beamWidth, selectionConfig.minDistance, parentIntersections);
    }
    else
        selectedExtensions = std::move(candidatePool);

    return selectedExtensions;
}