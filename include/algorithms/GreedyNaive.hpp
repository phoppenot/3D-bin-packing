#pragma once

#include <vector>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"
#include "Instance.hpp"
#include "evaluations/Metrics.hpp"


std::vector<Placement> greedyNaive(const Instance& instance, SearchStats* stats = nullptr);