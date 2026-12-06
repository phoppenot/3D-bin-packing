#include <algorithm>
#include <array>

#include "algorithms/PartialPacking.hpp"
#include "geometry/EmptySpaces.hpp"

namespace {
    // Increases the dimensions if the candidate placement sticks out
    void updateBoundingBox(Container &boundingBox, const Placement& candidate)
    {
        boundingBox.width = std::max(boundingBox.width, candidate.orientedBox.width + candidate.position.x);
        boundingBox.depth = std::max(boundingBox.depth, candidate.orientedBox.depth + candidate.position.y);
        boundingBox.height = std::max(boundingBox.height, candidate.orientedBox.height + candidate.position.z);
    }

    enum Projection {
        XY,
        XZ,
        YX,
        YZ,
        ZX,
        ZY
    };

    bool canTakeProjection(const Placement& candidate, const Placement& placed, Projection p)
    {
        const auto& candidateMin = candidate.position;
        const auto& placedMin = placed.position;

        const double candidateXMax = candidateMin.x + candidate.orientedBox.width;
        const double candidateYMax = candidateMin.y + candidate.orientedBox.depth;
        const double candidateZMax = candidateMin.z + candidate.orientedBox.height;

        const double placedXMax = placedMin.x + placed.orientedBox.width;
        const double placedYMax = placedMin.y + placed.orientedBox.depth;
        const double placedZMax = placedMin.z + placed.orientedBox.height;

        switch (p)
        {
        case XY:
            return  candidateMin.y >= placedYMax &&
                    placedMin.x <= candidateXMax &&
                    candidateXMax < placedXMax &&
                    placedMin.z <= candidateMin.z &&
                    candidateMin.z < placedZMax;
        case XZ:
            return  candidateMin.z >= placedZMax &&
                    placedMin.x <= candidateXMax &&
                    candidateXMax < placedXMax &&
                    placedMin.y <= candidateMin.y &&
                    candidateMin.y < placedYMax;
                    
        case YX:
            return  candidateMin.x >= placedXMax &&
                    placedMin.y <= candidateYMax &&
                    candidateYMax < placedYMax &&
                    placedMin.z <= candidateMin.z &&
                    candidateMin.z < placedZMax;

        case YZ:
            return  candidateMin.z >= placedZMax &&
                    placedMin.y <= candidateYMax &&
                    candidateYMax < placedYMax &&
                    placedMin.x <= candidateMin.x &&
                    candidateMin.x < placedXMax;

        case ZX:
            return  candidateMin.x >= placedXMax &&
                    placedMin.z <= candidateZMax &&
                    candidateZMax < placedZMax &&
                    placedMin.y <= candidateMin.y &&
                    candidateMin.y < placedYMax;

        case ZY:
            return  candidateMin.y >= placedYMax &&
                    placedMin.z <= candidateZMax &&
                    candidateZMax < placedZMax &&
                    placedMin.x <= candidateMin.x &&
                    candidateMin.x < placedXMax;
        default:
            return false;
        }
    }

    void updateExtremePoints(std::vector<Position> &extremePoints, const Placement& candidate, const std::vector<Placement>& packing, const Container& container, ExtremePointStrategy strategy)
    {

        // remove any extreme point that is inside the new box
        auto it = std::remove_if(extremePoints.begin(), extremePoints.end(),
            [&candidate](const Position& position){
                return isInside(position, candidate);
            });
        extremePoints.erase(it, extremePoints.end());

        const auto& candidatePos = candidate.position;
        const auto& candidateBox = candidate.orientedBox;

        std::vector<Position> newPoints;
        newPoints.reserve(9);

        if (strategy != ExtremePointStrategy::Adjacent) {
            // setting up for extreme points projections
            std::array<double, 6> maxBound{-1, -1, -1, -1, -1, -1};

            newPoints.resize(6);

            newPoints[XY] = Position{candidatePos.x + candidateBox.width, 0, candidatePos.z};
            newPoints[XZ] = Position{candidatePos.x + candidateBox.width, candidatePos.y, 0};
            newPoints[YX] = Position{0, candidatePos.y + candidateBox.depth, candidatePos.z};
            newPoints[YZ] = Position{candidatePos.x, candidatePos.y + candidateBox.depth, 0};
            newPoints[ZX] = Position{0, candidatePos.y, candidatePos.z + candidateBox.height};
            newPoints[ZY] = Position{candidatePos.x, 0, candidatePos.z + candidateBox.height};

            for (const auto& placed : packing) {

                const double xMax = placed.position.x + placed.orientedBox.width;
                const double yMax = placed.position.y + placed.orientedBox.depth;
                const double zMax = placed.position.z + placed.orientedBox.height;


                if (canTakeProjection(candidate, placed, YX) && (xMax > maxBound[YX])) {
                    newPoints[YX] = Position{xMax, candidatePos.y + candidateBox.depth, candidatePos.z};
                    maxBound[YX] = xMax;
                }

                if (canTakeProjection(candidate, placed, YZ) && (zMax > maxBound[YZ])) {
                    newPoints[YZ] = Position{candidatePos.x, candidatePos.y + candidateBox.depth, zMax};
                    maxBound[YZ] = zMax;
                }

                if (canTakeProjection(candidate, placed, XY) && (yMax > maxBound[XY])) {
                    newPoints[XY] = Position{candidatePos.x + candidateBox.width, yMax, candidatePos.z};
                    maxBound[XY] = yMax;
                }

                if (canTakeProjection(candidate, placed, XZ) && (zMax > maxBound[XZ])) {
                    newPoints[XZ] = Position{candidatePos.x + candidateBox.width, candidatePos.y, zMax};
                    maxBound[XZ] = zMax;
                }

                if (canTakeProjection(candidate, placed, ZX) && (xMax > maxBound[ZX])) {
                    newPoints[ZX] = Position{xMax, candidatePos.y, candidatePos.z + candidateBox.height};
                    maxBound[ZX] = xMax;
                }

                if (canTakeProjection(candidate, placed, ZY) && (yMax > maxBound[ZY])) {
                    newPoints[ZY] = Position{candidatePos.x, yMax, candidatePos.z + candidateBox.height};
                    maxBound[ZY] = yMax;
                }
            }
        }

        if (strategy != ExtremePointStrategy::Projected) {
            // Generate also close extreme points
            newPoints.push_back(Position{candidatePos.x + candidateBox.width, candidatePos.y, candidatePos.z});
            newPoints.push_back(Position{candidatePos.x, candidatePos.y + candidateBox.depth, candidatePos.z});
            newPoints.push_back(Position{candidatePos.x, candidatePos.y, candidatePos.z + candidateBox.height});
        }
        
        // addition of the new extreme points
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

        // sort by (z, y, x)
        std::sort(extremePoints.begin(), extremePoints.end(),
            [](const Position& a, const Position& b) {
                return std::tie(a.z, a.y, a.x) <
                    std::tie(b.z, b.y, b.x);
            });
    }
}

void applyPlacement(PartialPacking &partial, const Placement &placement, const Container &container, ExtremePointStrategy strategy, SearchStats* stats)
{
    // updating the bounding box
    updateBoundingBox(partial.boundingBox, placement);

    // remove unnecessary extreme points from the list
    updateExtremePoints(partial.extremePoints, placement, partial.placements, container, strategy);

    // place the box in the container
    partial.placements.push_back(placement);
    partial.packedVolume += volume(placement.orientedBox);
    // and in the tree
    partial.tree.insert(toAABB(placement));

    // generate the new empty spaces
    if (partial.tracksEmptySpaces)
        updateEmptySpaces(partial.emptySpaces, toAABB(placement), stats);
}

void collectSearchStats(const PartialPacking& partial, double minRemainingBoxVolume, const std::vector<OrientedBox>& medianBoxOrientations, SearchStats& stats)
{
    std::size_t largeSpaces = 0;
    std::size_t medianCompatibleSpaces = 0;

    for (const AABB& emptySpace : partial.emptySpaces) {
        if (volume(emptySpace) < minRemainingBoxVolume)
            continue;

        ++largeSpaces;

        const double width = emptySpace.max.x - emptySpace.min.x;
        const double depth = emptySpace.max.y - emptySpace.min.y;
        const double height = emptySpace.max.z - emptySpace.min.z;

        if (std::any_of(medianBoxOrientations.begin(), medianBoxOrientations.end(),
                        [&](const OrientedBox& box) {
                            return box.width <= width &&
                                   box.depth <= depth &&
                                   box.height <= height;
                        }))
            ++medianCompatibleSpaces;
    }

    stats.recordSearchState(partial.extremePoints.size(), partial.emptySpaces.size(), largeSpaces, medianCompatibleSpaces);
}

PartialPacking::PartialPacking(const Container& container, bool trackEmptySpaces) : tracksEmptySpaces(trackEmptySpaces)
{
    if (tracksEmptySpaces)
        emptySpaces.push_back(AABB{{0, 0, 0}, {container.width, container.depth, container.height}});
}
