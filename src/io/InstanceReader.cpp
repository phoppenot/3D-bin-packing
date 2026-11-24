#include <fstream>
#include <iostream>
#include <string>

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

    // Read boxes
    std::vector<Box> boxes;
    for (const auto& boxJson : data["boxes"]) {
        boxes.push_back(Box{boxJson["id"],
                            boxJson["height"],
                            boxJson["width"],
                            boxJson["depth"],
                            boxJson["weight"]});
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
