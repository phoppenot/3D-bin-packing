#include <iostream>
#include <iomanip>
#include <unordered_map>
#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "io/InstanceReader.hpp"
#include "algorithms/GreedyNaive.hpp"
#include "algorithms/GreedyExtremePoints.hpp"
#include "algorithms/BeamSearch.hpp"
#include "algorithms/BoxOrdering.hpp"
#include "algorithms/PartialPacking.hpp"
#include "algorithms/Scores.hpp"
#include "algorithms/Evaluations.hpp"
#include "io/ResultWriter.hpp"
#include "metrics/Metrics.hpp"
#include "Checker.hpp"


static void printMetricsHeader()
{
    std::cout << std::left  << std::setw(70) << "Algorithm"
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
                        << std::setw(10) << "Avg MES"
                        << std::setw(10) << "Max MES"
                        << std::setw(15) << "Avg Large MES"
                        << std::setw(15) << "Max Large MES"
                        << std::setw(20) << "Avg Compatible MES"
                        << std::setw(20) << "Max Compatible MES"
                        << std::setw(21) << "Avg Intersected MES"
                        << std::setw(18) << "Valid candidates"
                        << std::setw(12) << "Valid (%)"
                        << std::setw(15) << "Avg Parents"
                        << std::setw(15) << "Avg Children"
                        << std::setw(20) << "Single Parent (%)"
                        << std::setw(20) << "Avg Max Children"
                        << std::setw(8)  << "Valid"
          << '\n';

    std::cout << std::string(368, '-') << '\n';
}

void printMetrics(const std::string& algorithmName, const PackingMetrics& metrics)
{
    std::cout   << std::left  << std::setw(70) << algorithmName
                << std::right << std::fixed << std::setprecision(2)
                << std::setw(15) << metrics.runtime
                << std::setw(10) << metrics.packedBoxes
                << std::setw(10) << metrics.unpackedBoxes
                << std::setw(18) <<  100.0 * metrics.volumeUtilization
                << std::setw(10) << metrics.searchStats.averagePoints()
                << std::setw(10) << metrics.searchStats.maxPoints
                << std::setw(20) << metrics.searchStats.canPlaceCalls
                << std::setw(13) << metrics.searchStats.treeHeight
                << std::setw(16) << metrics.searchStats.averageLeafDepth
                << std::setw(20) << metrics.searchStats.collisionQueries
                << std::setw(17) << metrics.searchStats.visitedNodes
                << std::setw(20) << metrics.searchStats.averageVisitedNodes()
                << std::setw(10) << metrics.searchStats.averageEmptySpaces()
                << std::setw(10) << metrics.searchStats.maxEmptySpaces
                << std::setw(15) << metrics.searchStats.averageLargeEmptySpaces()
                << std::setw(15) << metrics.searchStats.maxLargeEmptySpaces
                << std::setw(20) << metrics.searchStats.averageMedianCompatibleSpaces()
                << std::setw(20) << metrics.searchStats.maxMedianCompatibleSpaces
                << std::setw(21) << metrics.searchStats.averageIntersectedEmptySpaces()
                << std::setw(18) << metrics.searchStats.validCandidates
                << std::setw(12) << (metrics.searchStats.canPlaceCalls == 0 ? 0.0 :
                                    100.0 * metrics.searchStats.validCandidates /
                                    metrics.searchStats.canPlaceCalls)
                << std::setw(15) << metrics.searchStats.averageSelectedParents()
                << std::setw(15) << metrics.searchStats.averageSelectedChildren()
                << std::setw(20) << 100.0 * metrics.searchStats.singleParentRatio()
                << std::setw(20) << metrics.searchStats.averageMaxChildrenPerParent()
                << std::setw(8)  << (metrics.valid ? "Yes" : "No")
                << '\n';
}

static const std::unordered_map<std::string, ScoreFunction> geometricScoreFunctions = {
    {"boundingBoxVolume", scores::boundingBoxVolume},
    {"boundingBoxSurface", scores::boundingBoxSurface},
    {"maxHeight", scores::maxHeight},
    {"weightedBottom", scores::weightedBottom},
    {"weightedTop", scores::weightedTop},
    {"weightedCenterHeight", scores::weightedCenterHeight},
    {"weightedDistanceToOrigin", scores::weightedDistanceToOrigin}
};

static const std::unordered_map<std::string, Evaluation> evaluations_ = {
    {"packedVolume", {evaluations::packedVolume, EmptySpaceEvaluation::None}},
    {"freeVolume", {evaluations::freeVolume, EmptySpaceEvaluation::None}},
    {"proportionalFreeVolume", {evaluations::proportionalFreeVolume, EmptySpaceEvaluation::None}},
    {"maxEmptySpaceCapacity", {evaluations::estimatedCapacity, EmptySpaceEvaluation::MaxCapacity}},
    {"disjointEmptySpaceCapacity", {evaluations::estimatedCapacity, EmptySpaceEvaluation::DisjointCapacity}}
};

static const std::unordered_map<std::string, ExtremePointStrategy> strategies = {
        {"Adjacent", ExtremePointStrategy::Adjacent},
        {"Projected", ExtremePointStrategy::Projected},
        {"Combined", ExtremePointStrategy::Combined}
};


void compareAlgorithms(const Instance& instance) {
    printMetricsHeader();

    std::vector<Placement> packing;

    SearchStats stats;

    double runtime = measureRuntime([&]() {
        packing = greedyNaive(instance, &stats);
    });

    const PackingMetrics metricsGreedyNaive = computeMetrics(instance, packing, runtime, stats);
    printMetrics("greedyNaive", metricsGreedyNaive);

    for (const auto& [name, score] : geometricScoreFunctions) {
        SearchStats stats;
        double runtime = measureRuntime([&]() {
            packing = greedyExtremePoints(instance, score, ExtremePointStrategy::Combined, &stats);
        });

        const PackingMetrics metricsGreedyExtremePoints = computeMetrics(instance, packing, runtime, stats);
        printMetrics(name, metricsGreedyExtremePoints);
    }

    const std::array<std::size_t, 4> beamWidths = {2, 20, 30, 35};
    const std::array<std::string, 1> selectedScores = {
        "weightedCenterHeight",
        //"weightedBottom",
        //"weightedDistanceToOrigin",
        //"boundingBoxVolume"
    };
    const std::array<std::string, 1> selectedEvaluations = {
        "packedVolume",
        //"freeVolume",
        //"proportionalFreeVolume",
        //"maxEmptySpaceCapacity",
        //"disjointEmptySpaceCapacity"
    };

    for (auto beamWidth : beamWidths) {
        for (const auto& scoreName : selectedScores) {
            const auto& score = geometricScoreFunctions.at(scoreName);
            for (const auto& evaluationName : selectedEvaluations) {
                const auto& evaluation = evaluations_.at(evaluationName);
                SearchStats stats;
                double runtime = measureRuntime([&]() {
                    packing = beamSearch(instance, beamWidth, ExtremePointStrategy::Combined, score, evaluation, &stats);
                });

                const PackingMetrics metrics = computeMetrics(instance, packing, runtime, stats);
                printMetrics("BeamSearch-" + std::to_string(beamWidth) + "-" + scoreName
                             + "-" + evaluationName, metrics);
            }
        }
    }
}



static std::size_t parseBeamWidth(const std::string& arg)
{
    if (arg.empty() || arg.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("Beam width must be a strictly positive integer.");

    const unsigned long long value = std::stoull(arg);

    if (value == 0 || value > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Beam width must be a strictly positive integer representable as std::size_t.");

    return static_cast<std::size_t>(value);
}


int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 9) {
        std::cerr << "Usages:\n"
            << argv[0] << " <instance.json> <algorithm> <output.json> [strategy] [beamWidth] [geometricScore] [evaluationFunction]\n"
            << argv[0] << " <instance.json> compare\n"
            << argv[0] << " benchmark <instance.json> <algorithm> <metrics.json> [strategy] [beamWidth] [geometricScore] [evaluationFunction]\n"
            << "greedyNaive: no additional arguments\n"
            << "<geometricScore>: strategy\n"
            << "beamSearch: strategy beamWidth geometricScore evaluationFunction\n"
            << "Geometric scores: boundingBoxVolume, boundingBoxSurface, maxHeight, weightedBottom, weightedTop, weightedCenterHeight, weightedDistanceToOrigin\n"
            << "Evaluation functions: packedVolume, freeVolume, proportionalFreeVolume\n";
        return 1;
    }

    try {
        const bool benchmarkMode = std::string(argv[1]) == "benchmark";
        const bool compareMode = !benchmarkMode && std::string(argv[2]) == "compare";

        if (!benchmarkMode && !compareMode) {
            if (argc < 4 || argc > 8)
                throw std::invalid_argument("Usage: <instance.json> <algorithm> <output.json> [strategy] [beamWidth] [geometricScore] [evaluationFunction]");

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
                if (argc != 4)
                    throw std::invalid_argument("greedyNaive takes no additional arguments.");

                packing = greedyNaive(instance);
            }
            else if (algorithmName == "greedyExtremePoints") {
                // Preserve the original command and default settings.
                if (argc != 4)
                    throw std::invalid_argument("greedyExtremePoints takes no additional arguments; use a score name to select a strategy.");

                packing = greedyExtremePoints(instance, scores::weightedTop, ExtremePointStrategy::Combined);
            }
            else if (algorithmName == "beamSearch") {
                if (argc != 8)
                    throw std::invalid_argument("beamSearch requires a strategy, a beam width, a geometric score and an evaluation function.");

                const std::string strategy = argv[4];
                const auto epStrategy = strategies.at(strategy);
                const std::size_t beamWidth = parseBeamWidth(argv[5]);
                const auto& scoreFunction = geometricScoreFunctions.at(argv[6]);
                const auto& evaluation = evaluations_.at(argv[7]);

                packing = beamSearch(instance, beamWidth, epStrategy, scoreFunction, evaluation);
            }
            else if (geometricScoreFunctions.find(algorithmName) != geometricScoreFunctions.end()) {
                if (argc != 5)
                    throw std::invalid_argument(algorithmName + " requires a strategy.");

                const std::string strategy = argv[4];
                const auto& scoreFunction = geometricScoreFunctions.at(algorithmName);
                const auto epStrategy = strategies.at(strategy);

                packing = greedyExtremePoints(instance, scoreFunction, epStrategy);
            }
            else {
                throw std::invalid_argument("Unknown algorithm: " + algorithmName);
            }

            // Validate packing
            if (!isValidPacking(instance, packing)) {
                throw std::runtime_error("Algorithm returned an invalid packing.");
            }

            // Write result
            writeResult(outputFilename, instance.container, packing);
        }
        else if (benchmarkMode)
        {
            if (argc < 5)
                throw std::invalid_argument("Usage: benchmark <instance.json> <algorithm> <metrics.json> [strategy] [beamWidth] [geometricScore] [evaluationFunction]");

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
                if (argc != 5)
                    throw std::invalid_argument("greedyNaive takes no additional arguments.");

                runtime = measureRuntime([&]() {
                    packing = greedyNaive(instance, &stats);
                });
            }
            else if (algorithmName == "beamSearch") {
                if (argc != 9)
                    throw std::invalid_argument("beamSearch requires a strategy, a beam width, a geometric score and an evaluation function.");

                const std::string strategy = argv[5];
                const auto epStrategy = strategies.at(strategy);
                const std::size_t beamWidth = parseBeamWidth(argv[6]);
                const auto& scoreFunction = geometricScoreFunctions.at(argv[7]);
                const auto& evaluation = evaluations_.at(argv[8]);

                runtime = measureRuntime([&]() {
                    packing = beamSearch(instance, beamWidth, epStrategy, scoreFunction, evaluation, &stats);
                });
            }
            else if (geometricScoreFunctions.find(algorithmName) != geometricScoreFunctions.end()) {
                if (argc != 6)
                    throw std::invalid_argument(algorithmName + " requires a strategy.");

                const std::string strategy = argv[5];

                const auto& scoreFunction = geometricScoreFunctions.at(algorithmName);
                const auto epStrategy = strategies.at(strategy);

                runtime = measureRuntime([&]() {
                    packing = greedyExtremePoints(instance, scoreFunction, epStrategy, &stats);
                });
            }
            else {
                throw std::invalid_argument("Unknown algorithm: " + algorithmName);
            }

            PackingMetrics metrics = computeMetrics(instance, packing, runtime, stats);

            writeMetrics(outputFilename, metrics);
        }

        else {
            if (argc != 3)
                throw std::invalid_argument("Usage: <instance.json> compare");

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