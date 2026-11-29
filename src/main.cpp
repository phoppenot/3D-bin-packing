#include <iostream>
#include <iomanip>
#include <unordered_map>

#include "io/InstanceReader.hpp"
#include "algorithms/GreedyNaive.hpp"
#include "algorithms/GreedyExtremePoints.hpp"
#include "algorithms/BoxOrdering.cpp"
#include "algorithms/PartialPacking.cpp"
#include "algorithms/Scores.cpp"
#include "io/ResultWriter.hpp"
#include "evaluations/Metrics.hpp"
#include "Checker.hpp"


static const std::unordered_map<std::string, ScoreFunction> algorithms = {
    {"lowestPosition", scores::lowestPosition},
    {"lowestTop", scores::lowestTop},
    {"closestToOrigin", scores::closestToOrigin},
    {"smallestBoundingBox", scores::smallestBoundingBox}
};

static const std::unordered_map<std::string, ExtremePointStrategy> strategies = {
        {"Adjacent", ExtremePointStrategy::Adjacent},
        {"Projected", ExtremePointStrategy::Projected},
        {"Combined", ExtremePointStrategy::Combined}
};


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
                        << std::setw(10) << "Avg EPs"
                        << std::setw(10) << "Max EPs"
                        << std::setw(20) << "Placement attempts"
                        << std::setw(13) << "Tree height"
                        << std::setw(16) << "Avg leaf depth"
                        << std::setw(20) << "Collision queries"
                        << std::setw(17) << "Visited nodes"
                        << std::setw(20) << "Avg visited nodes"
                        << std::setw(8)  << "Valid"
          << '\n';

    std::cout << std::string(217, '-') << '\n';

    std::vector<Placement> packing;

    SearchStats stats;

    double runtime = measureRuntime([&]() {
        packing = greedyNaive(instance, &stats);
    });

    std::cout   << std::left  << std::setw(30) << "greedyNaive"
                << std::right << std::fixed << std::setprecision(2)
                << std::setw(15) << runtime
                << std::setw(10) << placedBoxes(packing)
                << std::setw(10) << unplacedBoxes(packing, instance)
                << std::setw(15) << 100.0 * volumeUtilization(packing, instance.container)
                << std::setw(10) << stats.averagePoints()
                << std::setw(10) << stats.maxPoints
                << std::setw(20) << stats.canPlaceCalls
                << std::setw(13) << stats.treeHeight
                << std::setw(16) << stats.averageLeafDepth
                << std::setw(20) << stats.collisionQueries
                << std::setw(17) << stats.visitedNodes
                << std::setw(20) << stats.averageVisitedNodes()
                << std::setw(8)  << (isValidPacking(instance, packing) ? "Yes" : "No")
                << '\n';

    for (auto [name, score] : strategies) {
        SearchStats stats;
        double runtime = measureRuntime([&]() {
            packing = greedyExtremePoints(instance, score, ExtremePointStrategy::Combined, &stats);
        });
        std::cout   << std::left  << std::setw(30) << name
                    << std::right << std::fixed << std::setprecision(2)
                    << std::setw(15) << runtime
                    << std::setw(10) << placedBoxes(packing)
                    << std::setw(10) << unplacedBoxes(packing, instance)
                    << std::setw(15) << 100.0 * volumeUtilization(packing, instance.container)
                    << std::setw(10) << stats.averagePoints()
                    << std::setw(10) << stats.maxPoints
                    << std::setw(20) << stats.canPlaceCalls
                    << std::setw(13) << stats.treeHeight
                    << std::setw(16) << stats.averageLeafDepth
                    << std::setw(20) << stats.collisionQueries
                    << std::setw(17) << stats.visitedNodes
                    << std::setw(20) << stats.averageVisitedNodes()
                    << std::setw(8)  << (isValidPacking(instance, packing) ? "Yes" : "No")
                    << '\n';
    }
}



int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 6) {
        std::cerr << "Usages:\n"
            << argv[0] << " <instance.json> <algorithm> <output.json>\n"
            << argv[0] << " <instance.json> compare\n"
            << argv[0] << " benchmark <instance.json> <algorithm> <metrics.json> [strategy]"
            << std::endl;
        return 1;
    }

    try {
        if (argc == 4) {
            const std::string instanceFilename = argv[1];
            const std::string algorithmName = argv[2];
            const std::string outputFilename = argv[3];

            // Read instance
            Instance instance = readFile(instanceFilename);

            sortByDecreasingVolume(instance.boxes);

            // Temporary printing of the instance
            printInstance(instance);

            std::vector<Placement> packing;

            if (algorithmName == "greedyNaive") {
                packing = greedyNaive(instance);
            }
            else if (algorithmName == "greedyExtremePoints") {
                packing = greedyExtremePoints(instance, scores::lowestTop, ExtremePointStrategy::Combined);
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
        else if (argc >= 5)
        {
            const std::string instanceFilename = argv[2];
            const std::string algorithmName = argv[3];
            const std::string outputFilename = argv[4];

            // Read instance
            Instance instance = readFile(instanceFilename);

            sortByDecreasingVolume(instance.boxes);

            std::vector<Placement> packing;
            SearchStats stats;
            double runtime;

            if (algorithmName == "greedyNaive") {
                runtime = measureRuntime([&]() {
                    packing = greedyNaive(instance, &stats);
                });
            }
            else {
                const std::string strategy = argv[5];

                const auto& scoreFunction = algorithms.at(algorithmName);
                const auto epStrategy = strategies.at(strategy);

                runtime = measureRuntime([&]() {
                    packing = greedyExtremePoints(instance, scoreFunction, epStrategy, &stats);
                });
            }

            PackingMetrics metrics = computeMetrics(instance, packing, runtime, stats);

            writeMetrics(outputFilename, metrics);
        }
        
        else {
            const std::string instanceFilename = argv[1];

            // Read instance
            Instance instance = readFile(instanceFilename);

            sortByDecreasingVolume(instance.boxes);

            compareAlgorithms(instance);
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}