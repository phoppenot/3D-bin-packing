#pragma once

#include <chrono>
#include <utility>
#include <algorithm>
#include <unordered_map>

#include "geometry/Container.hpp"
#include "Instance.hpp"

template <typename Func, typename... Args>
double measureRuntime(Func&& func, Args&&... args)
{
    const auto start = std::chrono::steady_clock::now();

    std::forward<Func>(func)(std::forward<Args>(args)...);

    const auto end = std::chrono::steady_clock::now();

    return std::chrono::duration<double, std::milli>(end - start).count();
}

// Returns the ratio between the volume occupied by the boxes and the container volume
double volumeUtilization(const std::vector<Placement>& packing, const Container& container);

// Returns the number of boxes placed in the packing
std::size_t placedBoxes(const std::vector<Placement>& packing);

// Returns the number of boxes in the instance that were not placed in the packing
std::size_t unplacedBoxes(const std::vector<Placement>& packing, const Instance& instance);

struct SearchStats {
    std::size_t canPlaceCalls = 0;
    std::size_t validCandidates = 0;

    // AABB tree
    std::size_t collisionQueries = 0;
    std::size_t visitedNodes = 0;
    int treeHeight = -1;
    double averageLeafDepth = -1.0;


    std::size_t iterations = 0;
    // EPs
    std::size_t totalPoints = 0;
    std::size_t maxPoints = 0;
    // MES
    std::size_t totalEmptySpaces = 0;
    std::size_t maxEmptySpaces = 0;
    std::size_t totalLargeEmptySpaces = 0;
    std::size_t maxLargeEmptySpaces = 0;
    std::size_t totalMedianCompatibleSpaces = 0;
    std::size_t maxMedianCompatibleSpaces = 0;
    std::size_t emptySpaceUpdates = 0;
    std::size_t totalIntersectedEmptySpaces = 0;

    // Beam stats
    std::size_t beamIterations = 0;
    std::size_t totalSelectedParents = 0;
    std::size_t totalSelectedChildren = 0;
    std::size_t singleParentIterations = 0;
    std::size_t totalMaxChildrenPerParent = 0;

    std::size_t diversityIterations = 0;
    double totalAveragePackingDistance = 0.0;
    double totalMinPackingDistance = 0.0;
    std::size_t totalIdenticalPairs = 0;
    std::size_t totalComparedPairs = 0;

    bool measureDiversity = false;

    void recordSearchState(std::size_t points, std::size_t spaces, std::size_t largeSpaces, std::size_t medianCompatibleSpaces)
    {
        totalPoints += points;
        maxPoints = std::max(maxPoints, points);
        
        totalEmptySpaces += spaces;
        maxEmptySpaces = std::max(maxEmptySpaces, spaces);

        totalLargeEmptySpaces += largeSpaces;
        maxLargeEmptySpaces = std::max(maxLargeEmptySpaces, largeSpaces);

        totalMedianCompatibleSpaces += medianCompatibleSpaces;
        maxMedianCompatibleSpaces = std::max(maxMedianCompatibleSpaces, medianCompatibleSpaces);
        
        ++iterations;
    }

    void recordBeamDiversity(double averageDistance, double minDistance, std::size_t identicalPairs, std::size_t comparedPairs)
    {
        ++diversityIterations;
        
        totalIdenticalPairs += identicalPairs;
        totalMinPackingDistance += minDistance;
        totalComparedPairs += comparedPairs;
        totalAveragePackingDistance += averageDistance;
    }

    void recordCanPlaceCall()
    {
        ++canPlaceCalls;
    }

    void recordEmptySpaceUpdate(std::size_t intersectedSpaces)
    {
        totalIntersectedEmptySpaces += intersectedSpaces;
        ++emptySpaceUpdates;
    }

    void recordBeamSelection(const std::vector<std::size_t>& childrenPerParent)
    {
        ++beamIterations;

        std::size_t maxChildren = 0;
        std::size_t selectedParents = 0;

        for (std::size_t numberOfChildren : childrenPerParent) {
            selectedParents += numberOfChildren > 0 ? 1 : 0;
            totalSelectedChildren += numberOfChildren;
            maxChildren = std::max(maxChildren, numberOfChildren);
        }

        totalSelectedParents += selectedParents;
        singleParentIterations += selectedParents == 1 ? 1 : 0;
        totalMaxChildrenPerParent += maxChildren;
    }

    double averagePoints() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(totalPoints) / iterations;
    }

    double averageVisitedNodes() const
    {
        return collisionQueries == 0 ? 0.0 : static_cast<double>(visitedNodes) / collisionQueries;
    }

    double averageEmptySpaces() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(totalEmptySpaces) / iterations;
    }

    double averageLargeEmptySpaces() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(totalLargeEmptySpaces) / iterations;
    }
    double averageMedianCompatibleSpaces() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(totalMedianCompatibleSpaces) / iterations;
    }
    double averageIntersectedEmptySpaces() const
    {
        return emptySpaceUpdates == 0 ? 0.0 : static_cast<double>(totalIntersectedEmptySpaces) / emptySpaceUpdates;
    }

    double averageSelectedParents() const
    {
        return beamIterations == 0 ? 0.0 : static_cast<double>(totalSelectedParents) / beamIterations;
    }

    double averageSelectedChildren() const
    {
        return beamIterations == 0 ? 0.0 : static_cast<double>(totalSelectedChildren) / beamIterations;
    }

    double singleParentRatio() const
    {
        return beamIterations == 0 ? 0.0 : static_cast<double>(singleParentIterations) / beamIterations;
    }

    double averageMaxChildrenPerParent() const
    {
        return beamIterations == 0 ? 0.0 : static_cast<double>(totalMaxChildrenPerParent) / beamIterations;
    }

    double averagePackingDistance() const
    {
        return diversityIterations == 0 ? 0.0 : totalAveragePackingDistance / diversityIterations;
    }

    double averageMinPackingDistance() const
    {
        return diversityIterations == 0 ? 0.0 : totalMinPackingDistance / diversityIterations;
    }

    double identicalPairsRatio() const
    {
        return totalComparedPairs == 0 ? 0.0 : static_cast<double>(totalIdenticalPairs) / totalComparedPairs;
    }
};

struct PackingMetrics {
    double runtime;
    std::size_t packedBoxes;
    std::size_t unpackedBoxes;
    double volumeUtilization;
    bool valid;
    SearchStats searchStats;
};

PackingMetrics computeMetrics(
    const Instance& instance,
    const std::vector<Placement>& packing,
    double runtime,
    const SearchStats& stats);

std::size_t packingIntersectionSize(const std::vector<Placement>& a, const std::vector<Placement>& b, const std::unordered_map<int, std::size_t>& boxRanks);

double packingDistance(const std::vector<Placement>& a, const std::vector<Placement>& b, const std::unordered_map<int, std::size_t>& boxRanks);