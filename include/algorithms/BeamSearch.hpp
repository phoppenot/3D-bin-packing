#pragma once

#include "geometry/Box.hpp"
#include "Instance.hpp"
#include "evaluations/Metrics.hpp"
#include "algorithms/PartialPacking.hpp"

std::vector<Placement> beamSearch(const Instance& instance, std::size_t beamWidth, ExtremePointStrategy strategy, SearchStats* stats = nullptr);