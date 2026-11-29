#include "io/ResultWriter.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>


void writeResult(
    const std::string& filename,
    const Container& container,
    const std::vector<Placement>& placements
)
{
    nlohmann::json result;

    result["container"] = {
        {"width", container.width},
        {"depth", container.depth},
        {"height", container.height}
    };

    result["placements"] = nlohmann::json::array();

    for (const auto& placement : placements) {
        result["placements"].push_back({
            {"box", {
                {"id", placement.orientedBox.id},
                {"width", placement.orientedBox.width},
                {"depth", placement.orientedBox.depth},
                {"height", placement.orientedBox.height}
            }},
            {"position", {
                {"x", placement.position.x},
                {"y", placement.position.y},
                {"z", placement.position.z}
            }}
        });
    }

    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open output file: " + filename);
    }

    file << result.dump(4);
}

void writeMetrics(const std::string &filename, const PackingMetrics &metrics)
{
    nlohmann::json metricsData;

    metricsData = {
        {"runtime_ms", metrics.runtime},
        {"packed_boxes", metrics.packedBoxes},
        {"unpacked_boxes", metrics.unpackedBoxes},
        {"volume_utilization", metrics.volumeUtilization},
        {"average_extreme_points", metrics.searchStats.averagePoints()},
        {"max_extreme_points", metrics.searchStats.maxPoints},
        {"placement_attempts", metrics.searchStats.canPlaceCalls},
        {"valid", metrics.valid},
        {"tree_height", metrics.searchStats.treeHeight},
        {"average_leaf_depth", metrics.searchStats.averageLeafDepth},
        {"collision_queries", metrics.searchStats.collisionQueries},
        {"visited_nodes", metrics.searchStats.visitedNodes},
        {"average_visited_nodes", metrics.searchStats.averageVisitedNodes()}
    };

    std::ofstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open output file: " + filename);
    }

    file << metricsData.dump(4);
}
