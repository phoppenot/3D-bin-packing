#pragma once

#include "algorithms/PartialPacking.hpp"
#include "algorithms/Scores.hpp"
#include "Instance.hpp"
#include "evaluations/Metrics.hpp"

//
std::vector<Placement> greedyExtremePoints(const Instance& instance, const ScoreFunction& scoreFunction, ExtremePointStrategy strategy, SearchStats* stats = nullptr);