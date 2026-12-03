#pragma once

#include <memory>

#include "geometry/Box.hpp"

struct SearchStats;

struct AABB {
    Position min;
    Position max;
};

inline double volume(const AABB& bounds)
{
    return (bounds.max.x - bounds.min.x) * (bounds.max.y - bounds.min.y) * (bounds.max.z - bounds.min.z);
}

inline bool contains(const AABB& outer, const AABB& inner)
{
    return  outer.max.x >= inner.max.x && outer.min.x <= inner.min.x &&
            outer.max.y >= inner.max.y && outer.min.y <= inner.min.y &&
            outer.max.z >= inner.max.z && outer.min.z <= inner.min.z;
}

AABB toAABB(const Placement& placement);

AABB merge(const AABB& a, const AABB& b);

double surfaceArea(const AABB& bounds);

bool intersects(const AABB& a, const AABB& b);


/* We maintain the following invariant
- a leaf has no child
- an internal node has two children
- the bounding box of an internal node is the exact fusion of that of its children
- the root of an empty tree is null
*/
class AABBTree {
    public:
        void insert(const AABB& bounds);
        bool hasCollision(const AABB& bounds, SearchStats* stats = nullptr) const;
        int height() const;
        double averageLeafDepth() const;
        
        AABBTree() = default;
        AABBTree(const AABBTree& other);

        AABBTree& operator=(const AABBTree& other);
        AABBTree(AABBTree&& other) noexcept = default;
        AABBTree& operator=(AABBTree&& other) noexcept = default;

    private:
        struct Node {
            AABB bounds;
            std::unique_ptr<Node> left;
            std::unique_ptr<Node> right;
            int height = 0;

            bool isLeaf() const
            {
                return left == nullptr;
            }
        };

        std::unique_ptr<Node> root;

        static void insert(std::unique_ptr<Node>& node, const AABB& bounds);
        static bool hasCollision(const Node& node, const AABB& bounds, SearchStats* stats);
        static void collectLeafDepths(const Node& node, std::size_t depth, std::size_t& totalDepth, std::size_t& leafCount);
        static void updateNode(Node& node);
        static void rotateLeft(std::unique_ptr<Node>& node);
        static void rotateRight(std::unique_ptr<Node>& node);
        static void balance(std::unique_ptr<Node>& node);
        static std::unique_ptr<Node> clone(const Node& node);
};