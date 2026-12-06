#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <unordered_map>

#include "Checker.hpp"
#include "algorithms/BeamSearch.hpp"
#include "algorithms/GreedyExtremePoints.hpp"

namespace {

Placement unitPlacement(int id, double x)
{
    return Placement{OrientedBox{id, 1, 1, 1, 1}, Position{x, 0, 0}};
}

} // namespace

TEST(PackingDistanceTest, HandlesSkippedBoxesAndDifferentVectorLengths)
{
    const std::unordered_map<int, std::size_t> ranks{{8, 0}, {2, 1}, {5, 2}};
    const std::vector<Placement> a{unitPlacement(8, 0), unitPlacement(2, 1), unitPlacement(5, 2)};
    const std::vector<Placement> b{unitPlacement(8, 0), unitPlacement(5, 2)};
    EXPECT_EQ(packingIntersectionSize(a, b, ranks), 2u);
    EXPECT_NEAR(packingDistance(a, b, ranks), 1.0 / 3.0, 1e-12);
    EXPECT_DOUBLE_EQ(packingDistance(a, b, ranks), packingDistance(b, a, ranks));
}

TEST(PackingDistanceTest, DistinguishesExactPlacementsAndEmptyPackings)
{
    const std::unordered_map<int, std::size_t> ranks{{8, 0}};
    const std::vector<Placement> a{unitPlacement(8, 0)};
    const std::vector<Placement> b{unitPlacement(8, 1)};
    EXPECT_DOUBLE_EQ(packingDistance(a, a, ranks), 0.0);
    EXPECT_DOUBLE_EQ(packingDistance(a, b, ranks), 1.0);
    EXPECT_DOUBLE_EQ(packingDistance(a, {}, ranks), 1.0);
    EXPECT_DOUBLE_EQ(packingDistance({}, {}, ranks), 0.0);
}

TEST(ExtensionSelectionTest, ClassicalKeepsBestExtensionsInAscendingQualityOrder)
{
    ExtensionQueue queue(isBetter);
    for (double score : {3.0, 1.0, 5.0, 4.0})
        considerExtension(queue, Extension{0, std::nullopt, 0, 0, score}, 2);
    const auto selected = selectExtensions(queue, {}, 2, {}, {});
    ASSERT_EQ(selected.size(), 2u);
    EXPECT_DOUBLE_EQ(selected[0].evaluationScore, 4.0);
    EXPECT_DOUBLE_EQ(selected[1].evaluationScore, 5.0);
    EXPECT_TRUE(queue.empty());
}

TEST(ExtensionSelectionTest, DiversityPrefersDifferentParentHistory)
{
    const Container container{10, 10, 10};
    std::vector<PartialPacking> parents;
    parents.emplace_back(container);
    parents.emplace_back(container);
    parents[0].placements.push_back(unitPlacement(8, 0));
    parents[1].placements.push_back(unitPlacement(8, 2));
    const std::unordered_map<int, std::size_t> ranks{{8, 0}, {2, 1}};
    ExtensionQueue queue(isBetter);
    considerExtension(queue, Extension{0, unitPlacement(2, 4), 2, 0, 5}, 10);
    considerExtension(queue, Extension{0, unitPlacement(2, 5), 2, 0, 4}, 10);
    considerExtension(queue, Extension{1, unitPlacement(2, 4), 2, 0, 3}, 10);
    const auto selected = selectExtensions(queue, parents, 2, {5, 0.8}, ranks);
    // Neither alternative meets the 0.8 threshold relative to the best candidate.
    // Both distances are 2/3, so fallback retains quality.
    ASSERT_EQ(selected.size(), 2u);
    EXPECT_DOUBLE_EQ(selected.front().evaluationScore, 4.0);
    EXPECT_DOUBLE_EQ(selected.back().evaluationScore, 5.0);

    // A different new placement in the other parent gives distance 1.
    considerExtension(queue, Extension{0, unitPlacement(2, 4), 2, 0, 5}, 10);
    considerExtension(queue, Extension{0, unitPlacement(2, 5), 2, 0, 4}, 10);
    considerExtension(queue, Extension{1, unitPlacement(2, 6), 2, 0, 3}, 10);
    const auto diverse = selectExtensions(queue, parents, 2, {5, 0.8}, ranks);
    ASSERT_EQ(diverse.size(), 2u);
    EXPECT_EQ(diverse.front().parentIndex, 1u);
    EXPECT_DOUBLE_EQ(diverse.back().evaluationScore, 5.0);
}

TEST(EmptySpaceEvaluationTest, CapacityIsExpressedInVolumeUnits)
{
    const auto representative = orientations(Box{1, 2, 3, 4, 1});
    EXPECT_DOUBLE_EQ(estimatedCapacity(6, 6, 6, representative), 144.0);
    EXPECT_DOUBLE_EQ(estimatedCapacity(1, 1, 1, representative), 0.0);
    EXPECT_DOUBLE_EQ(estimatedCapacity(6, 6, 6, {}), 0.0);
}

TEST(BeamSearchTest, ClassicalAndDiversifiedPackingsAreValid)
{
    const Instance instance{Container{6, 6, 6}, {{8, 3, 3, 3, 1}, {2, 3, 3, 3, 1}, {5, 2, 2, 2, 1}}};
    const Evaluation evaluation{evaluations::packedVolume};
    for (const auto config : {BeamSelectionConfig{}, BeamSelectionConfig{5, 0.05}}) {
        SearchStats stats;
        stats.measureDiversity = true;
        const auto packing = beamSearch(instance, 3, ExtremePointStrategy::Combined,
            scores::weightedCenterHeight, evaluation, &stats, config);
        EXPECT_TRUE(isValidPacking(instance, packing));
        EXPECT_EQ(packing.size(), instance.boxes.size());
    }
}

TEST(BeamSearchTest, RejectsInvalidSelectionConfiguration)
{
    const Instance instance{Container{6, 6, 6}, {}};
    const Evaluation evaluation{evaluations::packedVolume};
    const BeamSelectionConfig overflow{std::numeric_limits<std::size_t>::max(), 0.05};
    EXPECT_THROW(beamSearch(instance, 2, ExtremePointStrategy::Combined,
        scores::weightedCenterHeight, evaluation, nullptr, overflow), std::invalid_argument);
}
