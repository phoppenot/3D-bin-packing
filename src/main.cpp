#include <iostream>

#include "io/InstanceReader.hpp"
#include "algorithms/GreedyNaive.hpp"
#include "io/ResultWriter.hpp"
#include "Checker.hpp"

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <instance.json> <algorithm> <output.json>\n";
        return 1;
    }

    try {
        const std::string instanceFilename = argv[1];
        const std::string algorithmName = argv[2];
        const std::string outputFilename = argv[3];

        // Read instance
        Instance instance = readFile(instanceFilename);

        // Temporary printing of the instance
        printInstance(instance);

        std::vector<Placement> packing;

        if (algorithmName == "greedyNaive") {
            packing = greedyNaive(instance);
        }
        else {
            throw std::invalid_argument(
                "Unknown algorithm: " + algorithmName
            );
        }

        // Validate packing
        if (!isValidPacking(instance, packing)) {
            throw std::runtime_error("Algorithm returned an invalid packing.");
        }

        // Write result
        writeResult(outputFilename, instance.container, packing);

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}