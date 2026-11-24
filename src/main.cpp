#include <iostream>

#include "io/InstanceReader.hpp"
#include "algorithms/GreedyNaive.hpp"
#include "io/ResultWriter.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: packing_solver <instance_file>\n";
        return 1;
    }

    try {
        Instance instance = readFile(argv[1]);

        printInstance(instance);

        std::vector<Placement> placements = greedyNaive(instance);

        writeResult("results/tiny_result.json", instance.container, placements);

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}