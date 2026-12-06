#include <gtest/gtest.h>

#include "geometry/Box.hpp"
#include "geometry/Container.hpp"

// ============================================================
// Intersection tests
// ============================================================

TEST(IntersectionTests, SeparatedBoxes) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {3, 0, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongX) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {2, 0, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongNegativeX) {
    Placement a{{1, 2, 2, 2, 1}, {2, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {0, 0, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongY) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {0, 2, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongNegativeY) {
    Placement a{{1, 2, 2, 2, 1}, {0, 2, 0}};
    Placement b{{2, 2, 2, 2, 1}, {0, 0, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongZ) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {0, 0, 2}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByFaceAlongNegativeZ) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 2}};
    Placement b{{2, 2, 2, 2, 1}, {0, 0, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByEdge) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {2, 2, 0}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, TouchingByVertex) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {2, 2, 2}};

    EXPECT_FALSE(intersects(a, b));
}

TEST(IntersectionTests, PartiallyOverlappingBoxes) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {1, 1, 1}};

    EXPECT_TRUE(intersects(a, b));
}

TEST(IntersectionTests, OneBoxInsideAnother) {
    Placement a{{1, 4, 4, 4, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {1, 1, 1}};

    EXPECT_TRUE(intersects(a, b));
}

TEST(IntersectionTests, IdenticalBoxes) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {0, 0, 0}};

    EXPECT_TRUE(intersects(a, b));
}

// ============================================================
// Container containment tests
// ============================================================

TEST(ContainerTests, BoxFullyInside) {
    Container container{10, 10, 10};

    Placement placement{{1, 2, 2, 2, 1}, {2, 2, 2}};

    EXPECT_TRUE(isInsideContainer(placement, container));
}

TEST(ContainerTests, BoxExactlyAtContainerBoundaries) {
    Container container{10, 10, 10};

    Placement placement{{1, 10, 10, 10, 1}, {0, 0, 0}};

    EXPECT_TRUE(isInsideContainer(placement, container));
}

TEST(ContainerTests, BoxSlightlyOutsideOneFace) {
    Container container{10, 10, 10};

    Placement placement{{1, 11, 2, 2, 1}, {0, 0, 0}};

    EXPECT_FALSE(isInsideContainer(placement, container));
}

TEST(ContainerTests, BoxOutsideTwoFaces) {
    Container container{10, 10, 10};

    Placement placement{{1, 3, 3, 2, 1}, {-1, 9, 0}};

    EXPECT_FALSE(isInsideContainer(placement, container));
}

TEST(ContainerTests, BoxCompletelyOutside) {
    Container container{10, 10, 10};

    Placement placement{{1, 2, 2, 2, 1}, {11, 11, 11}};

    EXPECT_FALSE(isInsideContainer(placement, container));
}

TEST(ContainerTests, BoxLargerThanContainer) {
    Container container{10, 10, 10};

    Placement placement{{1, 11, 10, 10, 1}, {0, 0, 0}};

    EXPECT_FALSE(isInsideContainer(placement, container));
}


// -----------------------------------------------------------------------------
// orientations()
// -----------------------------------------------------------------------------

TEST(OrientationsTest, AllDimensionsDifferent)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 6u);

    // Every orientation must be a valid permutation of the original dimensions.
    for (const auto& orientation : result)
        EXPECT_TRUE(isOrientation(box, orientation));
}

TEST(OrientationsTest, TwoEqualWidthAndDepth)
{
    Box box{1, 2.0, 2.0, 3.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 3u);

    for (const auto& orientation : result)
        EXPECT_TRUE(isOrientation(box, orientation));
}

TEST(OrientationsTest, TwoEqualWidthAndHeight)
{
    Box box{1, 2.0, 3.0, 2.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 3u);

    for (const auto& orientation : result)
        EXPECT_TRUE(isOrientation(box, orientation));
}

TEST(OrientationsTest, TwoEqualDepthAndHeight)
{
    Box box{1, 3.0, 2.0, 2.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 3u);

    for (const auto& orientation : result)
        EXPECT_TRUE(isOrientation(box, orientation));
}

TEST(OrientationsTest, AllDimensionsEqual)
{
    Box box{1, 2.0, 2.0, 2.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 1u);

    EXPECT_TRUE(isOrientation(box, result[0]));
}

TEST(OrientationsTest, AllOrientationsAreUnique)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 6u);

    for (std::size_t i = 0; i < result.size(); ++i) {
        for (std::size_t j = i + 1; j < result.size(); ++j) {
            EXPECT_FALSE(
                result[i].width == result[j].width &&
                result[i].depth == result[j].depth &&
                result[i].height == result[j].height
            );
        }
    }
}

TEST(OrientationsTest, PreserveIdAndWeight)
{
    Box box{42, 2.0, 3.0, 4.0, 15.0};

    std::vector<OrientedBox> result = orientations(box);

    ASSERT_EQ(result.size(), 6u);

    for (const auto& orientation : result) {
        EXPECT_EQ(orientation.id, box.id);
        EXPECT_EQ(orientation.weight, box.weight);
    }
}


// -----------------------------------------------------------------------------
// isOrientation()
// -----------------------------------------------------------------------------

TEST(IsOrientationTest, AcceptsOriginalOrientation)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};
    OrientedBox orientation{1, 2.0, 3.0, 4.0, 10.0};

    EXPECT_TRUE(isOrientation(box, orientation));
}

TEST(IsOrientationTest, AcceptsPermutedDimensions)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};

    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 3.0, 2.0, 4.0, 10.0}));
    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 4.0, 3.0, 2.0, 10.0}));
    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 2.0, 4.0, 3.0, 10.0}));
    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 3.0, 4.0, 2.0, 10.0}));
    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 4.0, 2.0, 3.0, 10.0}));
}

TEST(IsOrientationTest, RejectsDifferentId)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};
    OrientedBox orientation{2, 2.0, 3.0, 4.0, 10.0};

    EXPECT_FALSE(isOrientation(box, orientation));
}

TEST(IsOrientationTest, RejectsDifferentWeight)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};
    OrientedBox orientation{1, 2.0, 3.0, 4.0, 11.0};

    EXPECT_FALSE(isOrientation(box, orientation));
}

TEST(IsOrientationTest, RejectsDifferentDimensions)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};

    EXPECT_FALSE(isOrientation(box, OrientedBox{1, 2.0, 3.0, 5.0, 10.0}));
}

TEST(IsOrientationTest, RejectsSameVolumeButDifferentDimensions)
{
    Box box{1, 2.0, 3.0, 4.0, 10.0};

    // Same volume (24), but not a permutation of the original dimensions.
    OrientedBox orientation{1, 1.0, 4.0, 6.0, 10.0};

    EXPECT_FALSE(isOrientation(box, orientation));
}

TEST(IsOrientationTest, AcceptsRepeatedDimensions)
{
    Box box{1, 2.0, 2.0, 3.0, 10.0};

    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 3.0, 2.0, 2.0, 10.0}));
    EXPECT_TRUE(isOrientation(box, OrientedBox{1, 2.0, 3.0, 2.0, 10.0}));
}

TEST(IsOrientationTest, RejectsDifferentRepeatedDimensions)
{
    Box box{1, 2.0, 2.0, 3.0, 10.0};

    EXPECT_FALSE(isOrientation(box, OrientedBox{1, 2.0, 3.0, 3.0, 10.0}));
}


// -----------------------------------------------------------------------------
// canPlace()
// -----------------------------------------------------------------------------

TEST(canPlaceTest, ValidPlacementInEmptyContainer)
{
    Container container{10.0, 10.0, 10.0};
    Placement placement{{1, 3.0, 3.0, 3.0, 5.0}, {0.0, 0.0, 0.0}};
    std::vector<Placement> placements;

    EXPECT_TRUE(canPlace(placement, container, placements));
}

TEST(canPlaceTest, ValidPlacementWithExistingPlacements)
{
    Container container{10.0, 10.0, 10.0};

    Placement existing{{1, 3.0, 3.0, 3.0, 5.0}, {0.0, 0.0, 0.0}};
    Placement candidate{{2, 3.0, 3.0, 3.0, 5.0}, {3.0, 0.0, 0.0}};

    std::vector<Placement> placements{existing};

    EXPECT_TRUE(canPlace(candidate, container, placements));
}

TEST(canPlaceTest, RejectsPlacementOutsideContainer)
{
    Container container{10.0, 10.0, 10.0};
    Placement placement{{1, 3.0, 3.0, 3.0, 5.0}, {8.0, 0.0, 0.0}};
    std::vector<Placement> placements;

    EXPECT_FALSE(canPlace(placement, container, placements));
}

TEST(canPlaceTest, RejectsPlacementWithNegativeCoordinates)
{
    Container container{10.0, 10.0, 10.0};
    Placement placement{{1, 3.0, 3.0, 3.0, 5.0}, {-1.0, 0.0, 0.0}};
    std::vector<Placement> placements;

    EXPECT_FALSE(canPlace(placement, container, placements));
}

TEST(canPlaceTest, RejectsPlacementIntersectingExistingPlacement)
{
    Container container{10.0, 10.0, 10.0};

    Placement existing{{1, 4.0, 4.0, 4.0, 5.0}, {0.0, 0.0, 0.0}};
    Placement candidate{{2, 4.0, 4.0, 4.0, 5.0}, {2.0, 2.0, 2.0}};

    std::vector<Placement> placements{existing};

    EXPECT_FALSE(canPlace(candidate, container, placements));
}

TEST(canPlaceTest, AllowsFaceContact)
{
    Container container{10.0, 10.0, 10.0};

    Placement existing{{1, 3.0, 3.0, 3.0, 5.0}, {0.0, 0.0, 0.0}};
    Placement candidate{{2, 3.0, 3.0, 3.0, 5.0}, {3.0, 0.0, 0.0}};

    std::vector<Placement> placements{existing};

    EXPECT_TRUE(canPlace(candidate, container, placements));
}

TEST(canPlaceTest, RejectsIntersectionWithAnyExistingPlacement)
{
    Container container{10.0, 10.0, 10.0};

    Placement first{{1, 2.0, 2.0, 2.0, 5.0}, {0.0, 0.0, 0.0}};
    Placement second{{2, 3.0, 3.0, 3.0, 5.0}, {5.0, 5.0, 5.0}};
    Placement candidate{{3, 2.0, 2.0, 2.0, 5.0}, {1.0, 1.0, 1.0}};

    std::vector<Placement> placements{first, second};

    EXPECT_FALSE(canPlace(candidate, container, placements));
}

TEST(canPlaceTest, AllowsPlacementExactlyAtContainerBoundary)
{
    Container container{10.0, 10.0, 10.0};

    Placement placement{{1, 3.0, 3.0, 3.0, 5.0}, {7.0, 7.0, 7.0}};
    std::vector<Placement> placements;

    EXPECT_TRUE(canPlace(placement, container, placements));
}

TEST(canPlaceTest, DoesNotModifyExistingPlacements)
{
    Container container{10.0, 10.0, 10.0};

    Placement existing{{1, 3.0, 3.0, 3.0, 5.0}, {0.0, 0.0, 0.0}};
    Placement candidate{{2, 3.0, 3.0, 3.0, 5.0}, {3.0, 0.0, 0.0}};

    std::vector<Placement> placements{existing};

    EXPECT_TRUE(canPlace(candidate, container, placements));

    ASSERT_EQ(placements.size(), 1u);
    EXPECT_EQ(placements[0].position.x, 0.0);
    EXPECT_EQ(placements[0].orientedBox.id, 1);
}