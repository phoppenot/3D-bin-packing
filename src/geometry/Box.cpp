#include <array>
#include <algorithm>

#include "geometry/Box.hpp"

bool intersects(const Placement &a, const Placement &b)
{
    return 
        a.position.x < b.position.x + b.orientedBox.width &&
        b.position.x < a.position.x + a.orientedBox.width &&

        a.position.y < b.position.y + b.orientedBox.depth &&
        b.position.y < a.position.y + a.orientedBox.depth &&

        a.position.z < b.position.z + b.orientedBox.height &&
        b.position.z < a.position.z + a.orientedBox.height;
}

std::vector<OrientedBox> orientations(const Box& box)
{
    std::vector<OrientedBox> ori;
    // main orientation (w, d, h)
    ori.push_back(OrientedBox{box.id, box.width, box.depth, box.height, box.weight});
    
    bool sameWD = box.width == box.depth;
    bool sameWH = box.width == box.height;
    bool sameDH = box.depth == box.height;

    if (!sameWD) // orientation (d, w, h)
        ori.push_back(OrientedBox{box.id, box.depth, box.width, box.height, box.weight});
    
    if (!sameWH) // orientation (h, d, w)
        ori.push_back(OrientedBox{box.id, box.height, box.depth, box.width, box.weight});

    if (!sameDH) // orientation (w, h, d)
        ori.push_back(OrientedBox{box.id, box.width, box.height, box.depth, box.weight});

    if (!(sameWH || sameWD || sameDH)) {
        // orientation (d, h, w)
        ori.push_back(OrientedBox{box.id, box.depth, box.height, box.width, box.weight});
        // orientation (h, w, d)
        ori.push_back(OrientedBox{box.id, box.height, box.width, box.depth, box.weight});
    } 
    return ori;
}

bool isOrientation(const Box& box, const OrientedBox& orientation)
{
    if (box.id != orientation.id || box.weight != orientation.weight)
        return false;

    std::array<double, 3> a = {box.width, box.depth, box.height};
    std::array<double, 3> b = {orientation.width, orientation.depth, orientation.height};
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return a == b;
}

bool isInside(const Position& position, const Placement& placement)
{
    return
        placement.position.x <= position.x && position.x < placement.position.x + placement.orientedBox.width &&
        placement.position.y <= position.y && position.y < placement.position.y + placement.orientedBox.depth &&
        placement.position.z <= position.z && position.z < placement.position.z + placement.orientedBox.height;
}

double volume(const Box &box)
{
    return box.width * box.depth * box.height;
}

double volume(const OrientedBox &box)
{
    return box.width * box.depth * box.height;
}
