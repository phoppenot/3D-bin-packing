#include "metrics/Metrics.hpp"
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


std::size_t packingIntersectionSize(const std::vector<Placement>& a, const std::vector<Placement>& b, const std::unordered_map<int, std::size_t>& boxRanks)
{
    std::size_t i = 0, j = 0;
    std::size_t intersectionSize = 0;

    while (i < a.size() && j < b.size()) {
        const size_t indexA = boxRanks.at(a[i].orientedBox.id);
        const size_t indexB = boxRanks.at(b[j].orientedBox.id);

        if (indexA == indexB) {
            if (a[i] == b[j])
                ++intersectionSize;
            ++i;
            ++j;
        }
        else if (indexA > indexB)
            ++j;
        else
            ++i;
    }

    return intersectionSize;
}

double packingDistance(const std::vector<Placement>& a, const std::vector<Placement>& b, const std::unordered_map<int, std::size_t>& boxRanks)
{
    if (a.empty() && b.empty())
        return 0.0;

    std::size_t intersectionSize = packingIntersectionSize(a, b, boxRanks);
    return 1.0 - static_cast<double>(intersectionSize) / (a.size() + b.size() - intersectionSize);
}
