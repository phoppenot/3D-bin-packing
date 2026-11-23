#include "geometry/Box.hpp"

bool intersects(const Placement &a, const Placement &b)
{
    return 
        a.position.x < b.position.x + b.oriented_box.width && b.position.x < a.position.x + a.oriented_box.width &&
        a.position.y < b.position.y + b.oriented_box.depth && a.position.y < b.position.y + b.oriented_box.depth &&
        a.position.z < b.position.z + b.oriented_box.height && a.position.z < b.position.z + b.oriented_box.height;
}
