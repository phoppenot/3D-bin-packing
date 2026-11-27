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