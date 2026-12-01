#pragma once

#include <functional>
#include "geometry/Container.hpp"

struct EvaluationState {
    const Container& container;
    const Container& boundingBox;
    double packedVolume;
    double geometricScore;
    double remainingVolume;
};

using EvaluationFunction = std::function<double(const EvaluationState&)>;

namespace evaluations {
    double packedVolume(const EvaluationState& state);
    double freeVolume(const EvaluationState& state);
    double proportionalFreeVolume(const EvaluationState& state);
}