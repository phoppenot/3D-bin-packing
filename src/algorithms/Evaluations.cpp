

#include "algorithms/Evaluations.hpp"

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
