#include "geometry/AABB.hpp"


AABB toAABB(const Placement& placement)
{
    return  AABB{
        placement.position,
        Position{   placement.position.x + placement.orientedBox.width,
                    placement.position.y + placement.orientedBox.depth,
                    placement.position.z + placement.orientedBox.height}
    };
}

AABB merge(const AABB& a, const AABB& b)
{
    return AABB{
        Position{std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y), std::min(a.min.z, b.min.z)},
        Position{std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y), std::max(a.max.z, b.max.z)}
    };
}

double surfaceArea(const AABB& bounds)
{
    const double w = (bounds.max.x - bounds.min.x);
    const double d = (bounds.max.y - bounds.min.y);
    const double h = (bounds.max.z - bounds.min.z);

    return 2.0 * (w * d + w * h + d * h);
}

bool intersects(const AABB& a, const AABB& b)
{
    return
        a.min.x < b.max.x && b.min.x < a.max.x &&
        a.min.y < b.max.y && b.min.y < a.max.y &&
        a.min.z < b.max.z && b.min.z < a.max.z;
}

void AABBTree::insert(const AABB &bounds)
{
    insert(this->root, bounds);
}

bool AABBTree::hasCollision(const AABB &bounds) const
{
    return this->root && hasCollision(*root, bounds);
}

void AABBTree::insert(std::unique_ptr<Node> &node, const AABB &bounds)
{
    if (node == nullptr) {
        node = std::make_unique<Node>(Node{bounds, nullptr, nullptr});
        return;
    }

    if (node->isLeaf()) {
        const AABB newBounds = merge(node->bounds, bounds);
        
        node->left = std::make_unique<Node>(Node{node->bounds, nullptr, nullptr});
        node->right = std::make_unique<Node>(Node{bounds, nullptr, nullptr});

        node->bounds = newBounds;
        return;
    }

    // internal node
    const AABB newBoundsLeft = merge(node->left->bounds, bounds);
    const AABB newBoundsRight = merge(node->right->bounds, bounds);

    const double costLeft = surfaceArea(newBoundsLeft) - surfaceArea(node->left->bounds);
    const double costRight = surfaceArea(newBoundsRight) - surfaceArea(node->right->bounds);

    if (costLeft < costRight) {
        insert(node->left, bounds);
    }
    else {
        insert(node->right, bounds);
    }

    node->bounds = merge(node->left->bounds, node->right->bounds);
}

bool AABBTree::hasCollision(const Node &node, const AABB &bounds)
{
    if (!intersects(node.bounds, bounds))
        return false;
    
    if (node.isLeaf())
        return true;
    
    return hasCollision(*node.left, bounds) || hasCollision(*node.right, bounds);
}
