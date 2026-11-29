#include <algorithm>

#include "algorithms/BoxOrdering.hpp"

void sortByDecreasingVolume(std::vector<Box> &boxes)
{
    std::sort(boxes.begin(), boxes.end(), [](const Box& a, const Box& b){return a.width * a.depth * a.height > b.width * b.depth * b.height;});
}
