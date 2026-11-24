#include "evaluations/Metrics.hpp"

double volumeUtilization(const std::vector<Placement>& packing, const Container& container)
{
    double volume = 0.0;
    for (const auto& p : packing) {
        volume += p.orientedBox.width * p.orientedBox.depth * p.orientedBox.height;
    }
    return volume / (container.width * container.depth * container.height);
}

std::size_t placedBoxes(const std::vector<Placement>& packing)
{
    return packing.size();
}

std::size_t unplacedBoxes(const std::vector<Placement>& packing, const Instance& instance)
{
    return instance.boxes.size() - packing.size();
}