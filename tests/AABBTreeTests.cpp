#include <gtest/gtest.h>
#include <algorithm>
#include <random>
#include <vector>

#include "geometry/AABB.hpp"

TEST(AABBTreeTests, EmptyTree)
{
    const AABBTree tree;

    EXPECT_FALSE(tree.hasCollision(AABB{{0, 0, 0}, {2, 2, 2}}));
}

TEST(AABBTreeTests, SingleBox)
{
    AABBTree tree;

    tree.insert(AABB{{2, 2, 2}, {6, 6, 6}});

    // Partial intersection
    EXPECT_TRUE(tree.hasCollision(AABB{{4, 4, 4}, {8, 8, 8}}));

    // Contained box
    EXPECT_TRUE(tree.hasCollision(AABB{{3, 3, 3}, {4, 4, 4}}));

    // Identical box
    EXPECT_TRUE(tree.hasCollision(AABB{{2, 2, 2}, {6, 6, 6}}));

    // Containing box
    EXPECT_TRUE(tree.hasCollision(AABB{{0, 0, 0}, {10, 10, 10}}));

    // Disjoint box
    EXPECT_FALSE(tree.hasCollision(AABB{{7, 7, 7}, {9, 9, 9}}));
}

TEST(AABBTreeTests, TouchingBoxes)
{
    AABBTree tree;

    tree.insert(AABB{{0, 0, 0}, {2, 2, 2}});

    // Face contacts
    EXPECT_FALSE(tree.hasCollision(AABB{{2, 0, 0}, {4, 2, 2}}));
    EXPECT_FALSE(tree.hasCollision(AABB{{0, 2, 0}, {2, 4, 2}}));
    EXPECT_FALSE(tree.hasCollision(AABB{{0, 0, 2}, {2, 2, 4}}));

    // Edge contact
    EXPECT_FALSE(tree.hasCollision(AABB{{2, 2, 0}, {4, 4, 2}}));

    // Corner contact
    EXPECT_FALSE(tree.hasCollision(AABB{{2, 2, 2}, {4, 4, 4}}));
}

TEST(AABBTreeTests, MultipleBoxes)
{
    AABBTree tree;

    const std::vector<AABB> boxes{
        {{0, 0, 0}, {2, 2, 2}},
        {{5, 0, 0}, {7, 2, 2}},
        {{0, 5, 0}, {2, 7, 2}},
        {{0, 0, 5}, {2, 2, 7}},
        {{5, 5, 5}, {7, 7, 7}},
        {{10, 10, 10}, {12, 12, 12}}
    };

    for (const auto& box : boxes) {
        tree.insert(box);
    }

    for (std::size_t i = 0; i < boxes.size(); ++i) {
        EXPECT_TRUE(tree.hasCollision(boxes[i]))
            << "Missing box at index " << i;
    }

    EXPECT_FALSE(tree.hasCollision(AABB{{20, 20, 20}, {22, 22, 22}}));
}

TEST(AABBTreeTests, EmptySpaceInsideBounds)
{
    AABBTree tree;

    tree.insert(AABB{{0, 0, 0}, {2, 2, 2}});
    tree.insert(AABB{{8, 8, 8}, {10, 10, 10}});

    // The query intersects the root bounds but neither leaf.
    EXPECT_FALSE(tree.hasCollision(AABB{{4, 4, 4}, {6, 6, 6}}));
}

TEST(AABBTreeTests, IncrementalInsertion)
{
    AABBTree tree;
    std::vector<AABB> boxes;

    for (int i = 0; i < 50; ++i) {
        const double x = 4.0 * i;

        const AABB box{{x, 0, 0}, {x + 2, 2, 2}};

        // The new box does not intersect any previous box.
        ASSERT_FALSE(tree.hasCollision(box));

        tree.insert(box);
        boxes.push_back(box);

        // All previously inserted boxes must remain detectable.
        for (const auto& inserted : boxes) {
            ASSERT_TRUE(tree.hasCollision(inserted))
                << "Failure after insertion " << i;
        }
    }
}

namespace {

AABB randomAABB(std::mt19937& rng)
{
    std::uniform_int_distribution<int> coordinate(0, 100);
    std::uniform_int_distribution<int> dimension(1, 10);

    const double x = coordinate(rng);
    const double y = coordinate(rng);
    const double z = coordinate(rng);

    const double w = dimension(rng);
    const double d = dimension(rng);
    const double h = dimension(rng);

    return AABB{
        {x, y, z},
        {x + w, y + d, z + h}
    };
}

}

TEST(AABBTreeTests, RandomizedComparison)
{
    std::mt19937 rng(42);

    AABBTree tree;
    std::vector<AABB> boxes;

    constexpr int numberOfBoxes = 200;
    constexpr int queriesPerInsertion = 100;

    for (int i = 0; i < numberOfBoxes; ++i) {
        const AABB box = randomAABB(rng);

        tree.insert(box);
        boxes.push_back(box);

        // The newly inserted box must be detectable.
        ASSERT_TRUE(tree.hasCollision(box));

        for (int j = 0; j < queriesPerInsertion; ++j) {
            const AABB query = randomAABB(rng);

            const bool expected = std::any_of(
                boxes.begin(),
                boxes.end(),
                [&query](const AABB& placed) {
                    return intersects(placed, query);
                });

            ASSERT_EQ(tree.hasCollision(query), expected)
                << "Insertion: " << i
                << ", query: " << j
                << ", query min: ("
                << query.min.x << ", "
                << query.min.y << ", "
                << query.min.z << ")"
                << ", query max: ("
                << query.max.x << ", "
                << query.max.y << ", "
                << query.max.z << ")";
        }
    }
}

TEST(AABBTreeTests, BalancedTree)
{
    AABBTree tree;

    for (int i = 0; i < 128; ++i) {
        const double x = 4.0 * i;
        tree.insert(AABB{{x, 0, 0}, {x + 2, 2, 2}});
    }

    EXPECT_LE(tree.height(), 9);
}