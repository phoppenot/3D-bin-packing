#pragma once

#include "geometry/Box.hpp"
#include "Instance.hpp"
#include "evaluations/Metrics.hpp"
#include "algorithms/PartialPacking.hpp"
#include "algorithms/Scores.hpp"

std::vector<Placement> beamSearch(const Instance& instance, std::size_t beamWidth, ExtremePointStrategy strategy, const ScoreFunction& scoreFunction, SearchStats* stats = nullptr);