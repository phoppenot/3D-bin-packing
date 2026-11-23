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

TEST(IntersectionTests, TouchingByFace) {
    Placement a{{1, 2, 2, 2, 1}, {0, 0, 0}};
    Placement b{{2, 2, 2, 2, 1}, {2, 0, 0}};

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