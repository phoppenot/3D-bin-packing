#include <cmath>

#include "algorithms/Evaluations.hpp"


namespace {
    double estimatedCapacity(const Container& region, const std::vector<OrientedBox>& boxOrientations)
    {
        double capacity = 0.0;
        for (const auto& box : boxOrientations) {
            capacity = std::max(capacity, std::floor(region.width / box.width) * std::floor(region.depth / box.depth) * std::floor(region.height / box.height));
        }
        return capacity;
    }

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
