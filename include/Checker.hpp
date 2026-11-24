#pragma once

#include "io/Instance.hpp"



/*
Checks if the packing satisfies the following properties:
- Each packed box is fully inside the container
- Every pair of boxes is not intersecting
- Each box of the instance is packed at most once
- Each packed box is part of the instance
- The orientation is valid for each packed box
*/
bool isValidPacking(const Instance& instance, const std::vector<Placement>& packing);

