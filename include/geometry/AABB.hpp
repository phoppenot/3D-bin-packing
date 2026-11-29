#pragma once

#include <memory>

#include "geometry/Box.hpp"

struct AABB {
    Position min;
    Position max;
};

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
        bool hasCollision(const AABB& bounds) const;

    private:
        struct Node {
            AABB bounds;
            std::unique_ptr<Node> left;
            std::unique_ptr<Node> right;

            bool isLeaf() const
            {
                return left == nullptr;
            }
        };

        std::unique_ptr<Node> root;

        static void insert(std::unique_ptr<Node>& node, const AABB& bounds);
        static bool hasCollision(const Node& node, const AABB& bounds);
};