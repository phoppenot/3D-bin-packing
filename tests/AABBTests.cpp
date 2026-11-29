#include <gtest/gtest.h>
#include "geometry/AABB.hpp"

TEST(AABBTests, ToAABB)
{
    Placement placement;
    placement.position = Position{2, 3, 5};
    placement.orientedBox = OrientedBox{0, 4, 6, 8, 1};

    const AABB bounds = toAABB(placement);

    EXPECT_DOUBLE_EQ(bounds.min.x, 2);
    EXPECT_DOUBLE_EQ(bounds.min.y, 3);
    EXPECT_DOUBLE_EQ(bounds.min.z, 5);

    EXPECT_DOUBLE_EQ(bounds.max.x, 6);
    EXPECT_DOUBLE_EQ(bounds.max.y, 9);
    EXPECT_DOUBLE_EQ(bounds.max.z, 13);
}

TEST(AABBTests, MergeDisjointBoxes)
{
    const AABB a{{1, 2, 3}, {4, 5, 6}};
    const AABB b{{7, 0, 1}, {9, 3, 8}};

    const AABB result = merge(a, b);

    EXPECT_DOUBLE_EQ(result.min.x, 1);
    EXPECT_DOUBLE_EQ(result.min.y, 0);
    EXPECT_DOUBLE_EQ(result.min.z, 1);

    EXPECT_DOUBLE_EQ(result.max.x, 9);
    EXPECT_DOUBLE_EQ(result.max.y, 5);
    EXPECT_DOUBLE_EQ(result.max.z, 8);
}

TEST(AABBTests, MergeOverlappingBoxes)
{
    const AABB a{{0, 1, 2}, {5, 6, 7}};
    const AABB b{{2, 0, 4}, {8, 4, 9}};

    const AABB result = merge(a, b);

    EXPECT_DOUBLE_EQ(result.min.x, 0);
    EXPECT_DOUBLE_EQ(result.min.y, 0);
    EXPECT_DOUBLE_EQ(result.min.z, 2);

    EXPECT_DOUBLE_EQ(result.max.x, 8);
    EXPECT_DOUBLE_EQ(result.max.y, 6);
    EXPECT_DOUBLE_EQ(result.max.z, 9);
}

TEST(AABBTests, MergeContainedBox)
{
    const AABB a{{1, 2, 3}, {10, 12, 14}};
    const AABB b{{3, 4, 5}, {6, 7, 8}};

    const AABB result = merge(a, b);

    EXPECT_DOUBLE_EQ(result.min.x, a.min.x);
    EXPECT_DOUBLE_EQ(result.min.y, a.min.y);
    EXPECT_DOUBLE_EQ(result.min.z, a.min.z);

    EXPECT_DOUBLE_EQ(result.max.x, a.max.x);
    EXPECT_DOUBLE_EQ(result.max.y, a.max.y);
    EXPECT_DOUBLE_EQ(result.max.z, a.max.z);
}

TEST(AABBTests, SurfaceArea)
{
    // Dimensions: 3 x 4 x 5
    const AABB bounds{{1, 2, 3}, {4, 6, 8}};

    EXPECT_DOUBLE_EQ(surfaceArea(bounds), 94.0);
}

TEST(AABBTests, IntersectingBoxes)
{
    const AABB a{{0, 0, 0}, {4, 4, 4}};
    const AABB b{{2, 2, 2}, {6, 6, 6}};

    EXPECT_TRUE(intersects(a, b));
    EXPECT_TRUE(intersects(b, a));
}

TEST(AABBTests, IdenticalBoxes)
{
    const AABB a{{1, 2, 3}, {4, 5, 6}};

    EXPECT_TRUE(intersects(a, a));
}

TEST(AABBTests, ContainedBox)
{
    const AABB a{{0, 0, 0}, {10, 10, 10}};
    const AABB b{{2, 2, 2}, {4, 4, 4}};

    EXPECT_TRUE(intersects(a, b));
    EXPECT_TRUE(intersects(b, a));
}

TEST(AABBTests, DisjointBoxes)
{
    const AABB a{{0, 0, 0}, {2, 2, 2}};

    const AABB b{{3, 0, 0}, {5, 2, 2}};
    const AABB c{{0, 3, 0}, {2, 5, 2}};
    const AABB d{{0, 0, 3}, {2, 2, 5}};

    EXPECT_FALSE(intersects(a, b));
    EXPECT_FALSE(intersects(a, c));
    EXPECT_FALSE(intersects(a, d));

    EXPECT_FALSE(intersects(b, a));
    EXPECT_FALSE(intersects(c, a));
    EXPECT_FALSE(intersects(d, a));
}

TEST(AABBTests, TouchingFaces)
{
    const AABB a{{0, 0, 0}, {2, 2, 2}};

    const AABB b{{2, 0, 0}, {4, 2, 2}};
    const AABB c{{0, 2, 0}, {2, 4, 2}};
    const AABB d{{0, 0, 2}, {2, 2, 4}};

    EXPECT_FALSE(intersects(a, b));
    EXPECT_FALSE(intersects(a, c));
    EXPECT_FALSE(intersects(a, d));

    EXPECT_FALSE(intersects(b, a));
    EXPECT_FALSE(intersects(c, a));
    EXPECT_FALSE(intersects(d, a));
}

TEST(AABBTests, TouchingEdge)
{
    const AABB a{{0, 0, 0}, {2, 2, 2}};
    const AABB b{{2, 2, 0}, {4, 4, 2}};

    EXPECT_FALSE(intersects(a, b));
    EXPECT_FALSE(intersects(b, a));
}

TEST(AABBTests, TouchingCorner)
{
    const AABB a{{0, 0, 0}, {2, 2, 2}};
    const AABB b{{2, 2, 2}, {4, 4, 4}};

    EXPECT_FALSE(intersects(a, b));
    EXPECT_FALSE(intersects(b, a));
}