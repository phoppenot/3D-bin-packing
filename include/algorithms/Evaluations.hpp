#pragma once

#include <functional>

#include "geometry/Container.hpp"
#include "geometry/AABB.hpp"

// returns the estimated packable volume
double estimatedCapacity(double width, double depth, double height, const std::vector<OrientedBox>& boxOrientations);

double estimatedCapacity(const Container& region, const std::vector<OrientedBox>& boxOrientations);

double estimatedCapacity(const AABB& region, const std::vector<OrientedBox>& boxOrientations);

struct EvaluationState {
    const Container& container;
    const Container& boundingBox;
    double packedVolume;
    double geometricScore;
    double remainingVolume;
    const std::vector<OrientedBox>& medianBoxOrientations;
    double estimatedRemainingCapacity = 0.0;
};

using EvaluationFunction = std::function<double(const EvaluationState&)>;

namespace evaluations {
    double packedVolume(const EvaluationState& state);
    double freeVolume(const EvaluationState& state);
    double proportionalFreeVolume(const EvaluationState& state);
    double dimensionalFreeVolume(const EvaluationState& state);
    double proportionalDimensionalFreeVolume(const EvaluationState& state);
    double estimatedCapacity(const EvaluationState& state);
    double weightedMaxEmptySpaceCapacity(const EvaluationState& state);
}

enum class EmptySpaceEvaluation {
    None,
    MaxCapacity,
    DisjointCapacity
};

struct Evaluation {
    EvaluationFunction function;
    EmptySpaceEvaluation emptySpaceEvaluation = EmptySpaceEvaluation::None;
};