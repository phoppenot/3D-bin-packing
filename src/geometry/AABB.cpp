#include "geometry/AABB.hpp"
#include "evaluations/Metrics.hpp"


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

bool AABBTree::hasCollision(const AABB &bounds, SearchStats* stats) const
{
    if (stats)
        ++stats->collisionQueries;

    return this->root && hasCollision(*root, bounds, stats);
}

int AABBTree::height() const
{
    if (this->root == nullptr)
        return -1;

    return this->root->height;
}

double AABBTree::averageLeafDepth() const
{
    if (this->root == nullptr)
        return -1.0;

    std::size_t totalDepth = 0;
    std::size_t leafCount = 0;
    collectLeafDepths(*(this->root), 0, totalDepth, leafCount);

    return static_cast<double>(totalDepth) / leafCount;
}

AABBTree::AABBTree(const AABBTree& other) : root(other.root ? clone(*other.root) : nullptr) {}

AABBTree &AABBTree::operator=(const AABBTree &other)
{
    if (!other.root) {
        this->root = nullptr;
        return *this;
    }

    root = other.root ? clone(*other.root) : nullptr;

    return *this;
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

        updateNode(*node);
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

    updateNode(*node);
    balance(node);
}

bool AABBTree::hasCollision(const Node &node, const AABB &bounds, SearchStats* stats)
{
    if (stats)
        ++stats->visitedNodes;

    if (!intersects(node.bounds, bounds))
        return false;
    
    if (node.isLeaf())
        return true;
    
    return hasCollision(*node.left, bounds, stats) || hasCollision(*node.right, bounds, stats);
}

void AABBTree::collectLeafDepths(const Node &node, std::size_t depth, std::size_t &totalDepth, std::size_t &leafCount)
{
    if (node.isLeaf()) {
        totalDepth += depth;
        ++leafCount;
        return;
    }

    collectLeafDepths(*(node.left), depth + 1, totalDepth, leafCount);
    collectLeafDepths(*(node.right), depth + 1, totalDepth, leafCount);
}

void AABBTree::updateNode(Node &node)
{
    node.bounds = merge(node.left->bounds, node.right->bounds);
    node.height = 1 + std::max(node.left->height, node.right->height);
}

void AABBTree::rotateLeft(std::unique_ptr<Node> &node)
{
    auto rightChild = std::move(node->right);

    const int leftHeight = rightChild->left->height;
    const int rightHeight = rightChild->right->height;

    const bool moveRight =
        leftHeight > rightHeight ||
        (leftHeight == rightHeight &&
        surfaceArea(merge(node->left->bounds, rightChild->right->bounds)) <
        surfaceArea(merge(node->left->bounds, rightChild->left->bounds)));


    if (moveRight) {
        node->right = std::move(rightChild->right);
        rightChild->right = std::move(node);
        updateNode(*rightChild->right);
    }
    else {
        node->right = std::move(rightChild->left);
        rightChild->left = std::move(node);
        updateNode(*rightChild->left);
    }

    node = std::move(rightChild);
    updateNode(*node);
}

void AABBTree::rotateRight(std::unique_ptr<Node> &node)
{
    auto leftChild = std::move(node->left);

    const int leftHeight = leftChild->left->height;
    const int rightHeight = leftChild->right->height;

    const bool moveRight =
        leftHeight > rightHeight ||
        (leftHeight == rightHeight &&
        surfaceArea(merge(node->right->bounds, leftChild->right->bounds)) <
        surfaceArea(merge(node->right->bounds, leftChild->left->bounds)));


    if (moveRight) {
        node->left = std::move(leftChild->right);
        leftChild->right = std::move(node);
        updateNode(*leftChild->right);
    }
    else {
        node->left = std::move(leftChild->left);
        leftChild->left = std::move(node);
        updateNode(*leftChild->left);
    }

    node = std::move(leftChild);
    updateNode(*node);
}

void AABBTree::balance(std::unique_ptr<Node> &node)
{
    if (node->isLeaf())
            return;

    const int factor = node->right->height - node->left->height;

    if (factor > 1)
        rotateLeft(node);
    else if (factor < -1)
        rotateRight(node);
}

std::unique_ptr<AABBTree::Node> AABBTree::clone(const Node &node)
{
    auto newNode = std::make_unique<Node>(Node{node.bounds, nullptr, nullptr, node.height});
    if (!node.isLeaf()) {
        newNode->left = clone(*node.left);
        newNode->right = clone(*node.right);
    }
    
    return newNode;
}
