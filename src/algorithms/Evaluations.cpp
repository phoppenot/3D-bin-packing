#include <algorithm>
#include <cmath>

#include "algorithms/Evaluations.hpp"

double estimatedCapacity(double width, double depth, double height, const std::vector<OrientedBox>& boxOrientations)
{
    double capacity = 0.0;
    for (const auto& box : boxOrientations) {
        // estimate the occupied volume of a regular grid of representative boxes.
        capacity = std::max(capacity, std::floor(width / box.width) * std::floor(depth / box.depth) * std::floor(height / box.height) * volume(box));
    }
    return capacity;
}

double estimatedCapacity(const Container& region, const std::vector<OrientedBox>& boxOrientations)
{
    return estimatedCapacity(region.width, region.depth, region.height, boxOrientations);
}

double estimatedCapacity(const AABB& space, const std::vector<OrientedBox>& boxOrientations)
{
    return estimatedCapacity(space.max.x - space.min.x, space.max.y - space.min.y, space.max.z - space.min.z, boxOrientations);
}

namespace {
    double estimatedExternalCapacity(const EvaluationState& state)
    {
        const Container& container = state.container;
        const Container& boundingBox = state.boundingBox;

        const double topRegion = estimatedCapacity(Container{container.width, container.depth, container.height - boundingBox.height}, state.medianBoxOrientations);
        const double sideRegion = estimatedCapacity(Container{container.width - boundingBox.width, container.depth, container.height}, state.medianBoxOrientations);
        const double frontRegion = estimatedCapacity(Container{container.width, container.depth - boundingBox.depth, container.height}, state.medianBoxOrientations);
        return topRegion + sideRegion + frontRegion;
    }
}

double evaluations::packedVolume(const EvaluationState& state)
{
    return state.packedVolume;
}

double evaluations::freeVolume(const EvaluationState& state)
{
    const double boundingBoxVolume = volume(state.boundingBox);
    const double exploitableVolume = volume(state.container) - boundingBoxVolume + 0.5 * (boundingBoxVolume - state.packedVolume);
    
    return state.packedVolume + std::min(state.remainingVolume, exploitableVolume);
}

double evaluations::proportionalFreeVolume(const EvaluationState& state)
{
    const double containerVolume = volume(state.container);
    const double remainingCapacity = containerVolume - state.packedVolume;

    if (remainingCapacity <= 0.0)
        return state.packedVolume;

    const double boundingBoxVolume = volume(state.boundingBox);
    const double exploitableVolume = containerVolume - boundingBoxVolume + 0.5 * (boundingBoxVolume - state.packedVolume);

    return state.packedVolume + std::min(state.remainingVolume, remainingCapacity) * exploitableVolume / remainingCapacity;
}

double evaluations::dimensionalFreeVolume(const EvaluationState& state)
{
    const double boundingBoxVolume = volume(state.boundingBox);
    const double exploitableVolume = estimatedExternalCapacity(state) + 0.5 * (boundingBoxVolume - state.packedVolume);
    
    return state.packedVolume + std::min(state.remainingVolume, exploitableVolume);
}

double evaluations::proportionalDimensionalFreeVolume(const EvaluationState& state)
{
    const double containerVolume = volume(state.container);
    const double remainingCapacity = containerVolume - state.packedVolume;

    if (remainingCapacity <= 0.0)
        return state.packedVolume;

    const double boundingBoxVolume = volume(state.boundingBox);
    const double exploitableVolume = estimatedExternalCapacity(state) + 0.5 * (boundingBoxVolume - state.packedVolume);

    return state.packedVolume + std::min(state.remainingVolume, remainingCapacity) * exploitableVolume / remainingCapacity;
}

double evaluations::estimatedCapacity(const EvaluationState& state)
{
    return state.packedVolume + std::min(state.remainingVolume, state.estimatedRemainingCapacity);
}

double evaluations::weightedMaxEmptySpaceCapacity(const EvaluationState& state)
{
    return state.packedVolume + 0.25 * std::min(state.remainingVolume, state.estimatedRemainingCapacity);
}