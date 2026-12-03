#include <algorithm>
#include <limits>
#include <optional>
#include <tuple>

#include "algorithms/GreedyExtremePoints.hpp"
#include "geometry/AABB.hpp"

std::vector<Placement> greedyExtremePoints(const Instance &instance, const ScoreFunction &scoreFunction, ExtremePointStrategy strategy, SearchStats* stats)
{
    PartialPacking partial(instance.container);

    const PackingState state{instance.container, partial.placements, partial.boundingBox};

    std::vector<Box> boxes = instance.boxes;

    for (const auto& box : boxes) {
        
        // performance check
        if (stats != nullptr)
            collectSearchStats(partial, 0.0, {}, *stats);

        std::optional<Placement> bestCandidate;
        double bestScore = std::numeric_limits<double>::infinity();

        forEachCandidate(box, partial, instance.container,
            [&](const Placement& candidate) {
                const double score = scoreFunction(candidate, state, partial.geometricScore);

                if (score < bestScore) {
                    bestScore = score;
                    bestCandidate = candidate;
                }
            },
            stats
        );

        // checking if a candidate has been selected
        if (bestCandidate) {
            applyPlacement(partial, *bestCandidate, instance.container, strategy, stats);
            partial.geometricScore = bestScore;
        }
    }

    if (stats != nullptr) {
        stats->treeHeight = partial.tree.height();
        stats->averageLeafDepth = partial.tree.averageLeafDepth();
    }

    return partial.placements;
}

