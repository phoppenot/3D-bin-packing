#include <iostream>
#include <iomanip>

#include "io/InstanceReader.hpp"
#include "algorithms/GreedyNaive.hpp"
#include "algorithms/GreedyExtremePoints.hpp"
#include "io/ResultWriter.hpp"
#include "evaluations/Metrics.hpp"
#include "Checker.hpp"


void compareAlgorithms(const Instance& instance) {
    const std::vector<std::pair<std::string, ScoreFunction>> strategies = {
        {"lowestPosition", scores::lowestPosition},
        {"lowestTop", scores::lowestTop},
        {"closestToOrigin", scores::closestToOrigin},
        {"smallestBoundingBox", scores::smallestBoundingBox}
    };

    std::cout << std::left  << std::setw(30) << "Algorithm"
          << std::right << std::setw(15) << "Runtime (ms)"
                        << std::setw(10) << "Packed"
                        << std::setw(10) << "Unpacked"
                        << std::setw(18) << "Utilization (%)"
                        << std::setw(8)  << "Valid"
          << '\n';

    std::cout << std::string(91, '-') << '\n';

    std::vector<Placement> packing;

    double runtime = measureRuntime([&]() {
        packing = greedyNaive(instance);
    });

    std::cout << std::left  << std::setw(30) << "greedyNaive"
          << std::right << std::fixed << std::setprecision(2)
          << std::setw(15) << runtime
          << std::setw(10) << placedBoxes(packing)
          << std::setw(10) << unplacedBoxes(packing, instance)
          << std::setw(15) << 100.0 * volumeUtilization(packing, instance.container)
          << std::setw(8)  << (isValidPacking(instance, packing) ? "Yes" : "No")
          << '\n';

    for (auto [name, score] : strategies) {
        double runtime = measureRuntime([&]() {
            packing = greedyExtremePoints(instance, score);
        });
        std::cout << std::left  << std::setw(30) << name
          << std::right << std::fixed << std::setprecision(2)
          << std::setw(15) << runtime
          << std::setw(10) << placedBoxes(packing)
          << std::setw(10) << unplacedBoxes(packing, instance)
          << std::setw(15) << 100.0 * volumeUtilization(packing, instance.container)
          << std::setw(8)  << (isValidPacking(instance, packing) ? "Yes" : "No")
          << '\n';
    }
}



int main(int argc, char* argv[]) {
    if (argc != 4 && argc !=3) {
        std::cerr << "Usages:\n"
            << argv[0] << " <instance.json> <algorithm> <output.json>\n"
            << argv[0] << " <instance.json> compare\n";
        return 1;
    }

    try {
        if (argc == 4) {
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
            else if (algorithmName == "greedyExtremePoints") {
                packing = greedyExtremePoints(instance, scores::lowestTop);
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
        else {
            const std::string instanceFilename = argv[1];

            // Read instance
            Instance instance = readFile(instanceFilename);

            compareAlgorithms(instance);
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}