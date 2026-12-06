#include <queue>
#include <optional>
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <unordered_map>

#include "algorithms/BeamSearch.hpp"
#include "geometry/EmptySpaces.hpp"

namespace {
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

    void collectBeamDiversity(const std::vector<PartialPacking>& beam, const std::unordered_map<int, std::size_t>& boxRanks, SearchStats& stats, std::size_t iteration) {        
        if (beam.size() < 2)
            return;

        double totalDistance = 0.0;
        double minDistance = 1.0;
        std::size_t identicalPairs = 0;
        std::size_t comparedPairs = 0;

        for (std::size_t i = 1; i < beam.size(); ++i) {
            for (std::size_t j = 0; j < i; ++j) {
                double distance = packingDistance(beam[i].placements, beam[j].placements, boxRanks);

                totalDistance += distance;
                minDistance = std::min(minDistance, distance);
                comparedPairs++;
                identicalPairs += distance == 0.0 ? 1 : 0;
            }
        }
        stats.recordBeamDiversity(totalDistance / comparedPairs, minDistance, identicalPairs, comparedPairs);

        //if ((iteration + 1) % 100 == 0) {
        //    std::cout << "Iteration " << iteration + 1
        //            << " | Avg distance: " << totalDistance / comparedPairs
        //            << " | Min distance: " << minDistance
        //            << '\n';
        //}
    }
}

std::vector<Placement> beamSearch(const Instance &instance, std::size_t beamWidth, ExtremePointStrategy strategy, const ScoreFunction& scoreFunction, const Evaluation& evaluation, SearchStats *stats, const BeamSelectionConfig& selectionConfig)
{
    if (beamWidth == 0)
        throw std::invalid_argument("Beam width must be strictly positive.");
    
    if (selectionConfig.poolMultiplier == 0)
        throw std::invalid_argument("Pool multiplier must be strictly positive.");

    if (!(selectionConfig.minDistance >= 0.0 && selectionConfig.minDistance <= 1.0))
        throw std::invalid_argument("Minimum distance must be between 0 and 1.");

    // forces some minimal distance between two selected beam search candidates
    const bool diversify = selectionConfig.minDistance > 0.0;

    // increase the number of potential candidates to improve diversity
    const std::size_t poolSize = diversify ? (beamWidth * selectionConfig.poolMultiplier) : beamWidth;
    const bool needsBoxRanks = diversify || (stats && stats->measureDiversity);

    std::unordered_map<int, std::size_t> boxRanks;
    if (needsBoxRanks)
        boxRanks.reserve(instance.boxes.size());

    double remainingVolume = 0.0;
    
    for (std::size_t i = 0; i < instance.boxes.size(); ++i) {
        const Box& box = instance.boxes[i];

        remainingVolume += volume(box);

        if (needsBoxRanks)
            boxRanks.emplace(box.id, i);
    }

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

        // generating new extensions (lighter than partial packing)
        for (std::size_t parentIndex = 0; parentIndex < beam.size(); ++parentIndex) {
            const PartialPacking& parent = beam[parentIndex];

            // performance check
            if (stats != nullptr)
                collectSearchStats(parent, minRemainingBoxVolume, parentMedianOrientations, *stats);
            bool foundCandidate = false;

            // compute MES capacities only if used
            std::vector<EmptySpaceCapacity> capacities;
            if (evaluation.emptySpaceEvaluation != EmptySpaceEvaluation::None) {
                capacities = computeEmptySpaceCapacities(parent.emptySpaces, childMedianOrientations);

                if (evaluation.emptySpaceEvaluation == EmptySpaceEvaluation::DisjointCapacity)
                    capacities = selectDisjointEmptySpaces(capacities);
            }

            // generating and evaluating a new candidate for each position/orientation of the box
            forEachCandidate(box, parent, instance.container,
                [&](const Placement& candidate) {
                    foundCandidate = true;
                    Extension candidateExtension = makeExtension(parentIndex, parent, candidate, instance.container, scoreFunction, remainingVolume, evaluation, childMedianOrientations, capacities);
                    considerExtension(extensions, candidateExtension, poolSize);
                },
                stats
            );

            // if no orientation of the box can be placed
            if (!foundCandidate) {
                Extension candidateExtension = makeExtension(parentIndex, parent, std::nullopt, instance.container, scoreFunction, remainingVolume, evaluation, childMedianOrientations, capacities);
                considerExtension(extensions, candidateExtension, poolSize);
            }
        }

        // keeping only beamWidth extensions following the selectionConfig rule
        std::vector<Extension> selectedExtensions = selectExtensions(extensions, beam, beamWidth, selectionConfig, boxRanks);

        // counting the number of children for each parent
        std::vector<std::size_t> remainingChildren(beam.size(), 0);
        for (const auto& extension : selectedExtensions)
            ++remainingChildren[extension.parentIndex];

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

        if (stats && stats->measureDiversity)
            collectBeamDiversity(beam, boxRanks, *stats, i);
    }

    // the best packing must be at the end
    PartialPacking& best = beam.back();

    if (stats != nullptr) {
        stats->treeHeight = best.tree.height();
        stats->averageLeafDepth = best.tree.averageLeafDepth();
    }

    return std::move(best.placements);
}
