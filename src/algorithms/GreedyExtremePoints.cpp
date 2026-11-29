#include <algorithm>
#include <limits>
#include <optional>
#include <tuple>

#include "algorithms/GreedyExtremePoints.hpp"
#include "geometry/AABB.hpp"

std::vector<Placement> greedyExtremePoints(const Instance &instance, const ScoreFunction &scoreFunction, ExtremePointStrategy strategy, SearchStats* stats)
{
    PartialPacking partial;

    const PackingState state{
        instance.container,
        partial.placements,
        partial.boundingBox
    };

    std::vector<Box> boxes = instance.boxes;

    // Initializing packing state
    Container boundingBox{0, 0, 0}; // packing always start in (0, 0, 0)

    for (const auto& box : boxes) {
        
        // performance check
        if (stats != nullptr)
            stats->recordExtremePoints(partial.extremePoints.size());

        std::optional<Placement> bestCandidate;
        double bestScore = std::numeric_limits<double>::infinity();

        // going through all the orientations and all the extreme points
        // to find the best combination (lowest score)
        for (const auto& oriented_box : orientations(box)) {
            for (size_t i = 0; i < partial.extremePoints.size(); ++i) {
                const Position point = partial.extremePoints[i];
                const Placement candidate = Placement{oriented_box, point};

                // testing if can be placed
                if (canPlace(candidate, instance.container, partial.tree, stats)) {
                    // compute score
                    double score = scoreFunction(candidate, state);
                    if (score < bestScore) {
                        bestScore = score;
                        bestCandidate = candidate;
                    }
                }
            }
        }
        // checking if a candidate has been selected
        if (bestCandidate)
            applyPlacement(partial, *bestCandidate, instance.container, strategy);
    }

    if (stats != nullptr) {
        stats->treeHeight = partial.tree.height();
        stats->averageLeafDepth = partial.tree.averageLeafDepth();
    }

    return partial.placements;
}

