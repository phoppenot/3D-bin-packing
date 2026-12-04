#include <queue>
#include <optional>
#include <stdexcept>

#include "algorithms/BeamSearch.hpp"
#include "geometry/EmptySpaces.hpp"

namespace {
    struct Extension {
        std::size_t parentIndex;
        std::optional<Placement> placement;
        double packedVolume;
        double geometricScore;
        double evaluationScore;
    };

    bool isBetter(const Extension& a, const Extension& b)
    {
        if (a.evaluationScore != b.evaluationScore)
            return a.evaluationScore > b.evaluationScore;

        return a.geometricScore < b.geometricScore;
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

    Extension makeExtension(std::size_t parentIndex, const PartialPacking& parent, const std::optional<Placement>& placement, const Container& container, const ScoreFunction& scoreFunction, double remainingVolume, const Evaluation& evaluation, const std::vector<OrientedBox>& medianBoxOrientations, const std::vector<EmptySpaceCapacity>& capacities)
    {
        double newPackedVolume = parent.packedVolume;
        double newGeometricScore = parent.geometricScore;
        Container newBoundingBox = parent.boundingBox;

        double estimatedRemainingCapacity = 0.0;

        if (!capacities.empty()) {
            if (evaluation.emptySpaceEvaluation == EmptySpaceEvaluation::MaxCapacity) {
                if (placement)
                    estimatedRemainingCapacity = maxRemainingCapacity(capacities, toAABB(*placement), medianBoxOrientations);
                else
                    estimatedRemainingCapacity = capacities.front().capacity;
            }
            else if (evaluation.emptySpaceEvaluation == EmptySpaceEvaluation::DisjointCapacity) {
                if (placement)
                    estimatedRemainingCapacity = totalRemainingCapacity(
                        capacities, toAABB(*placement), medianBoxOrientations);
                else {
                    for (const EmptySpaceCapacity& space : capacities)
                        estimatedRemainingCapacity += space.capacity;
                }
            }
        }

        if (placement) {
            const PackingState packingState{container, parent.placements, parent.boundingBox};
            newPackedVolume += volume(placement->orientedBox);
            newGeometricScore = scoreFunction(*placement, packingState, parent.geometricScore);
            newBoundingBox = expandedBoundingBox(parent.boundingBox, *placement);
        }

        const EvaluationState state{container, newBoundingBox, newPackedVolume, newGeometricScore, remainingVolume, medianBoxOrientations, estimatedRemainingCapacity};

        const double evaluationScore = evaluation.function(state);

        return Extension{parentIndex, placement, newPackedVolume, newGeometricScore, evaluationScore};
    }
}

std::vector<Placement> beamSearch(const Instance &instance, std::size_t beamWidth, ExtremePointStrategy strategy, const ScoreFunction& scoreFunction, const Evaluation& evaluation, SearchStats *stats)
{
    if (beamWidth == 0)
        throw std::invalid_argument("Beam width must be strictly positive.");

    double remainingVolume = 0.0;
    for (Box box : instance.boxes)
        remainingVolume += volume(box);

    std::size_t remainingCount = instance.boxes.size();
    const double minRemainingBoxVolume = instance.boxes.empty() ? 0.0 : volume(instance.boxes.back());

    // First solution: empty packing
    std::vector<PartialPacking> beam;
    beam.emplace_back(instance.container, evaluation.emptySpaceEvaluation != EmptySpaceEvaluation::None);

    for (std::size_t i = 0; i < instance.boxes.size(); ++i) {

        const Box& box = instance.boxes[i];
        --remainingCount;
        remainingVolume -= volume(box);

        // Median box for parent statistics
        const auto parentMedianOrientations = orientations(instance.boxes[i + (remainingCount + 1) / 2]);

        // Median box for child evaluation
        std::vector<OrientedBox> childMedianOrientations;
        if (remainingCount > 0) {
            childMedianOrientations = orientations(instance.boxes[i + 1 + remainingCount / 2]);
        }
        else {
            remainingVolume = 0.0;
        }
        

        std::priority_queue<Extension, std::vector<Extension>, decltype(&isBetter)> extensions(isBetter);

        for (std::size_t parentIndex = 0; parentIndex < beam.size(); ++parentIndex) {
            const PartialPacking& parent = beam[parentIndex];

            // performance check
            if (stats != nullptr)
                collectSearchStats(parent, minRemainingBoxVolume, parentMedianOrientations, *stats);
            bool foundCandidate = false;

            std::vector<EmptySpaceCapacity> capacities;
            if (evaluation.emptySpaceEvaluation != EmptySpaceEvaluation::None) {
                capacities = computeEmptySpaceCapacities(parent.emptySpaces, childMedianOrientations);

                if (evaluation.emptySpaceEvaluation == EmptySpaceEvaluation::DisjointCapacity)
                    capacities = selectDisjointEmptySpaces(capacities);
            }

            forEachCandidate(box, parent, instance.container,
                [&](const Placement& candidate) {
                    foundCandidate = true;
                    Extension candidateExtension = makeExtension(parentIndex, parent, candidate, instance.container, scoreFunction, remainingVolume, evaluation, childMedianOrientations, capacities);
                    considerExtension(extensions, candidateExtension, beamWidth);
                },
                stats
            );

            // if no box can be placed
            if (!foundCandidate) {
                Extension candidateExtension = makeExtension(parentIndex, parent, std::nullopt, instance.container, scoreFunction, remainingVolume, evaluation, childMedianOrientations, capacities);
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

        if (stats)
            stats->recordBeamSelection(remainingChildren);

        // Construct the next beam from the selected extensions.
        std::vector<PartialPacking> nextBeam;
        nextBeam.reserve(selectedExtensions.size());

        for (const Extension& selectedExtension : selectedExtensions) {
            PartialPacking& parent = beam[selectedExtension.parentIndex];
            // reuse the parent if selectedExtension is the last child
            PartialPacking child = (--remainingChildren[selectedExtension.parentIndex] == 0) ? std::move(parent) : parent;
            child.geometricScore = selectedExtension.geometricScore;

            // update the packign if a box was added
            if (selectedExtension.placement) {
                applyPlacement(child, *selectedExtension.placement, instance.container, strategy, stats);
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
