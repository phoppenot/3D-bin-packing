#pragma once

#include <chrono>
#include <utility>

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
    std::size_t totalPoints = 0;
    std::size_t maxPoints = 0;
    std::size_t iterations = 0;
    std::size_t canPlaceCalls = 0;
    std::size_t collisionQueries = 0;
    std::size_t visitedNodes = 0;

    int treeHeight = -1;
    double averageLeafDepth = -1.0;

    void recordExtremePoints(std::size_t count)
    {
        totalPoints += count;
        maxPoints = std::max(maxPoints, count);
        ++iterations;
    }

    void recordCanPlaceCall()
    {
        ++canPlaceCalls;
    }

    double averagePoints() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(totalPoints) / iterations;
    }

    double averageVisitedNodes() const
    {
        return iterations == 0 ? 0.0 : static_cast<double>(visitedNodes) / collisionQueries;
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