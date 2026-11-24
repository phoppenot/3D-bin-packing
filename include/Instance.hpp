#pragma once

#include <vector>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"

struct Instance {
    Container container;
    std::vector<Box> boxes;
};
