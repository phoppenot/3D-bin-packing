#include <algorithm>
#include <limits>
#include <optional>

#include "algorithms/GreedyExtremePoints.hpp"





double scores::lowestPosition(const Placement &candidate, const PackingState &state)
{
    return candidate.position.z;
}

double scores::lowestTop(const Placement &candidate, const PackingState &state)
{
    return candidate.position.z + candidate.orientedBox.height;
}

double scores::closestToOrigin(const Placement &candidate, const PackingState &state)
{
    return candidate.position.x + candidate.position.y + candidate.position.z;
}

double scores::smallestBoundingBox(const Placement &candidate, const PackingState &state)
{
    return
        std::max(state.boundingBox.width, candidate.position.x + candidate.orientedBox.width) *
        std::max(state.boundingBox.depth, candidate.position.y + candidate.orientedBox.depth) *
        std::max(state.boundingBox.height, candidate.position.z + candidate.orientedBox.height);
}

// Increases the dimensions if the candidate placement sticks out
void updateBoundingBox(Container &boundingBox, const Placement& candidate)
{
    boundingBox.width = std::max(boundingBox.width, candidate.orientedBox.width + candidate.position.x);
    boundingBox.depth = std::max(boundingBox.depth, candidate.orientedBox.depth + candidate.position.y);
    boundingBox.height = std::max(boundingBox.height, candidate.orientedBox.height + candidate.position.z);
}

void updateExtremePoints(std::vector<Position> &extremePoints, const Placement& candidate, const std::vector<Placement>& packing, const Container& container)
{
    // remove any point that is inside the new box
    auto it = std::remove_if(extremePoints.begin(), extremePoints.end(),
        [&candidate](const Position& position){
            return isInside(position, candidate);
        });
    extremePoints.erase(it, extremePoints.end());

    // Generate new extreme points
    const std::array<Position, 3> newPoints{{
        {candidate.position.x + candidate.orientedBox.width, candidate.position.y, candidate.position.z},
        {candidate.position.x, candidate.position.y + candidate.orientedBox.depth, candidate.position.z},
        {candidate.position.x, candidate.position.y, candidate.position.z + candidate.orientedBox.height}
    }};

    for (const auto& point : newPoints) {
    // Check container boundaries
    if (point.x >= container.width ||
        point.y >= container.depth ||
        point.z >= container.height)
        continue;

    // Check for duplicates
    if (std::find(extremePoints.begin(), extremePoints.end(), point) != extremePoints.end())
        continue;
    
    // Check whether the point is already occupied
    if (std::any_of(packing.begin(), packing.end(),
        [&point](const Placement& placement) {return isInside(point, placement);}))
        continue;

    extremePoints.push_back(point);
    }
}

std::vector<Placement> greedyExtremePoints(const Instance &instance, const ScoreFunction &scoreFunction)
{
    std::vector<Placement> packing;
    std::vector<Position> extremePoints = {{0, 0, 0}};

    std::vector<Box> boxes = instance.boxes;

    // Sorting the boxes by decreasing sizes
    std::sort(boxes.begin(), boxes.end(), [](const Box& a, const Box& b){return a.width * a.depth * a.height > b.width * b.depth * b.height;});

    // Initializing packing state
    Container boundingBox{0, 0, 0}; // packing always start in (0, 0, 0)

    PackingState state = {instance.container, packing, boundingBox};

    for (const auto& box : boxes) {
        
        std::optional<Placement> bestCandidate;
        double bestScore = std::numeric_limits<double>::infinity();

        // going through all the orientations and all the extreme points
        // to find the best combination (lowest score)
        for (const auto& oriented_box : orientations(box)) {
            for (size_t i = 0; i < extremePoints.size(); ++i) {
                const Position point = extremePoints[i];
                const Placement candidate = Placement{oriented_box, point};
                if (canPlace(candidate, instance.container, packing)) {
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
        if (bestCandidate) {
            // updating the bounding box
            updateBoundingBox(boundingBox, *bestCandidate);

            // remove unnecessary extreme points from the list
            updateExtremePoints(extremePoints, *bestCandidate, packing, instance.container);

            // place the box in the container
            packing.push_back(*bestCandidate);
        }
    }

    return packing;
}

