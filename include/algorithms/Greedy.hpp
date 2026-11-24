#pragma once

#include <vector>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"
#include "io/Instance.hpp"


std::vector<Placement> greedyAlgo(const Instance& instance);