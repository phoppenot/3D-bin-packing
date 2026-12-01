#pragma once

#include "geometry/Box.hpp"
#include "Instance.hpp"
#include "metrics/Metrics.hpp"
#include "algorithms/PartialPacking.hpp"
#include "algorithms/Scores.hpp"
#include "algorithms/Evaluations.hpp"

std::vector<Placement> beamSearch(const Instance& instance, std::size_t beamWidth, ExtremePointStrategy strategy, const ScoreFunction& scoreFunction, const EvaluationFunction& evaluationFunction, SearchStats* stats = nullptr);