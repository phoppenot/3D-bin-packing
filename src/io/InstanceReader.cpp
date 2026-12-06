#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <iostream>
#include <string>
#include <unordered_set>

#include "io/InstanceReader.hpp"

Instance readFile(const std::string& filename)
{
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open file: " + filename);
    }

    nlohmann::json data;

    try {
        file >> data;
    }
    catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(
            "Invalid JSON in file " + filename + ": " + e.what()
        );
    }

    // Read Container
    Container c = Container{data["container"]["width"],
                            data["container"]["depth"],
                            data["container"]["height"]};

    if (c.width <= 0 || c.depth <= 0 || c.height <= 0)
        throw std::runtime_error("Invalid container dimensions: all dimensions must be strictly positive.");

    // Read boxes
    std::vector<Box> boxes;
    std::unordered_set<int> ids;
    for (const auto& boxJson : data["boxes"]) {
        const Box box = Box{boxJson["id"],
                            boxJson["width"],
                            boxJson["depth"],
                            boxJson["height"],
                            boxJson["weight"]};
        if (box.width <= 0 || box.depth <= 0 || box.height <= 0)
            throw std::runtime_error("Invalid box dimensions: all dimensions must be strictly positive.");
        if (!ids.insert(box.id).second)
            throw std::runtime_error("Duplicate box id: " + std::to_string(box.id));
        boxes.push_back(box);
    }

    return Instance{c, boxes};
}

void printInstance(const Instance& instance)
{
    std::cout   << "Container: "
                << instance.container.height << " x "
                << instance.container.width << " x "
                << instance.container.depth << "\n";

    std::cout << "Boxes:\n";
    for (const auto& box : instance.boxes) {
        std::cout   << "  Box " << box.id
                    << ": "
                    << box.width << " x "
                    << box.depth << " x "
                    << box.height
                    << ", weight = " << box.weight
                    << "\n";
    }
}
