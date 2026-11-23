#pragma once

#include "geometry/Box.hpp"

struct Container {
    double width;
    double height;
    double depth;
};

bool isInsideContainer(
    const Placement& placement,
    const Container& container
);