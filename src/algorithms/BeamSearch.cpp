#include <queue>
#include <optional>
#include <stdexcept>

#include "algorithms/BeamSearch.hpp"

namespace {
    struct Extension {
        std::size_t parentIndex;
        std::optional<Placement> placement;
        double packedVolume;
        double boundingBoxVolume;
    };

    bool isBetter(const Extension& a, const Extension& b)
    {
        if (a.packedVolume != b.packedVolume)
            return a.packedVolume > b.packedVolume;

        return a.boundingBoxVolume < b.boundingBoxVolume;
    }

    void considerExtension(std::priority_queue<Extension, std::vector<Extension>, decltype(&isBetter)> &extensions, const Extension& candidate, std::size_t beamWidth)
    {
        // room for another candidate
        if (extensions.size() < beamWidth) {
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

    Extension makeExtension(std::size_t parentIndex, const PartialPacking& parent, const std::optional<Placement>& placement)
    {
        if (!placement)
            return Extension{parentIndex, placement, parent.packedVolume, volume(parent.boundingBox)};
        
        const double newPackedVolume = parent.packedVolume + volume(placement->orientedBox);
        const double newBoundingBoxVolume = volume(expandedBoundingBox(parent.boundingBox, *placement));
        return Extension{parentIndex, placement, newPackedVolume, newBoundingBoxVolume};
    }
}

std::vector<Placement> beamSearch(const Instance &instance, std::size_t beamWidth, ExtremePointStrategy strategy, SearchStats *stats)
{
    if (beamWidth == 0)
        throw std::invalid_argument("Beam width must be strictly positive.");

    // First solution: empty packing
    std::vector<PartialPacking> beam(1);

    for (const auto& box : instance.boxes) {

        std::priority_queue<Extension, std::vector<Extension>, decltype(&isBetter)> extensions(isBetter);

        for (std::size_t i = 0; i < beam.size(); ++i) {
            const PartialPacking& parent = beam[i];

            // performance check
            if (stats != nullptr)
                stats->recordExtremePoints(parent.extremePoints.size());

            bool foundCandidate = false;

            forEachCandidate(box, parent, instance.container,
                [&](const Placement& candidate) {
                    foundCandidate = true;
                    Extension candidateExtension = makeExtension(i, parent, candidate);
                    considerExtension(extensions, candidateExtension, beamWidth);
                },
                stats
            );

            // if no box can be placed
            if (!foundCandidate) {
                Extension candidateExtension = makeExtension(i, parent, std::nullopt);
                considerExtension(extensions, candidateExtension, beamWidth);
            }
        }

        // count siblings to avoid extra copies of parent
        std::vector<std::size_t> remainingChildren(beam.size(), 0);
        std::vector<Extension> selectedExtensions;
        selectedExtensions.reserve(extensions.size());

        while (!extensions.empty()) {
            selectedExtensions.push_back(extensions.top());
            ++remainingChildren[extensions.top().parentIndex];
            extensions.pop();
        }

        // Construct the next beam from the selected extensions.
        std::vector<PartialPacking> nextBeam;
        nextBeam.reserve(selectedExtensions.size());

        for (const Extension& selectedExtension : selectedExtensions) {
            PartialPacking& parent = beam[selectedExtension.parentIndex];
            // reuse the parent if selectedExtension is the last child
            PartialPacking child = (--remainingChildren[selectedExtension.parentIndex] == 0) ? std::move(parent) : parent;

            // update the packign if a box was added
            if (selectedExtension.placement) {
                applyPlacement(child, *selectedExtension.placement, instance.container, strategy);
            }
            nextBeam.push_back(std::move(child));
        }
        beam = std::move(nextBeam);
    }

    // the best packing must be at the end
    PartialPacking& best = beam.back();

    if (stats != nullptr) {
        stats->treeHeight = best.tree.height();
        stats->averageLeafDepth = best.tree.averageLeafDepth();
    }

    return std::move(best.placements);
}
