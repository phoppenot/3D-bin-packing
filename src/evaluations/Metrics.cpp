#include "evaluations/Metrics.hpp"
#include "Checker.hpp"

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

PackingMetrics computeMetrics(const Instance &instance, const std::vector<Placement> &packing, double runtime, const SearchStats &stats)
{
    PackingMetrics packingMetrics;
    packingMetrics.runtime = runtime;
    packingMetrics.searchStats = stats;

    packingMetrics.packedBoxes = packing.size();
    packingMetrics.unpackedBoxes = instance.boxes.size() - packingMetrics.packedBoxes;


    double packedVolume = 0.0;
    for (const auto& p : packing) {
        packedVolume += p.orientedBox.width * p.orientedBox.depth * p.orientedBox.height;
    }
    packingMetrics.volumeUtilization = packedVolume / (instance.container.width * instance.container.depth * instance.container.height);

    packingMetrics.valid = isValidPacking(instance, packing);

    return packingMetrics;
}
